//
//          Copyright (c) 2026, Gittyup Community
//
// This software is licensed under the MIT License. The LICENSE.md file
// describes the conditions under which this software may be distributed.
//

#include "Test.h"

#include "cred/GitCredential.h"
#include <QFile>
#include <QTemporaryDir>

class TestGitCredential : public QObject {
  Q_OBJECT

private slots:
  void findsHelperInGitExecPath();
  void failsWhenHelperIsMissing();
};

void TestGitCredential::findsHelperInGitExecPath() {
  QTemporaryDir dir;
  QVERIFY(dir.isValid());

#ifdef Q_OS_WIN
  // "echo" in a batch file ends lines with CRLF, but helpers use LF. "type"
  // copies the response file unchanged.
  QFile response(dir.filePath("response.txt"));
  QVERIFY(response.open(QFile::WriteOnly));
  QByteArray responseData = "username=user\npassword=secret\n";
  QCOMPARE(response.write(responseData), responseData.size());
  response.close();

  QString name = "git-credential-fake.bat";
  QByteArray script =
      "@echo off\r\nmore >nul\r\ntype \"%~dp0response.txt\"\r\n";
#else
  QString name = "git-credential-fake";
  QByteArray script =
      "#!/bin/sh\ncat >/dev/null\necho username=user\necho password=secret\n";
#endif

  QString path = dir.filePath(name);
  QFile file(path);
  QVERIFY(file.open(QFile::WriteOnly));
  QCOMPARE(file.write(script), script.size());
  file.close();
  QVERIFY(QFile::setPermissions(path, QFile::ReadOwner | QFile::WriteOwner |
                                          QFile::ExeOwner));

  // "git --exec-path" prints GIT_EXEC_PATH when it is set.
  qputenv("GIT_EXEC_PATH", dir.path().toLocal8Bit());

  QString username;
  QString password;
  bool found =
      GitCredential("fake").get("https://example.com", username, password);

  qunsetenv("GIT_EXEC_PATH");

  QVERIFY(found);
  QCOMPARE(username, QString("user"));
  QCOMPARE(password, QString("secret"));
}

void TestGitCredential::failsWhenHelperIsMissing() {
  QTemporaryDir dir;
  QVERIFY(dir.isValid());
  qputenv("GIT_EXEC_PATH", dir.path().toLocal8Bit());

  QString username;
  QString password;
  bool found =
      GitCredential("fake").get("https://example.com", username, password);

  qunsetenv("GIT_EXEC_PATH");

  QVERIFY(!found);
}

TEST_MAIN(TestGitCredential)
#include "GitCredential.moc"
