//
//          Copyright (c) 2026, Gittyup Community
//
// This software is licensed under the MIT License. The LICENSE.md file
// describes the conditions under which this software may be distributed.
//

#include "Test.h"

#include "git/Commit.h"
#include "git/Index.h"
#include "git/Repository.h"
#include "index/Index.h"

#include <QDate>
#include <QFile>
#include <QProcess>

using namespace Test;

class TestSearch : public QObject {
  Q_OBJECT

private slots:
  void initTestCase();
  void commits_data();
  void commits();

private:
  ScratchRepository mRepo;
};

void TestSearch::initTestCase() {
  const QStringList messages = {
      "[JD] 1234567 - Changes to something",
      "Fix #445 in 12 places",
      "Revert 3F2A9B1",
  };

  for (const QString &message : messages) {
    QFile file(mRepo->workdir().filePath("test"));
    QVERIFY(file.open(QFile::WriteOnly | QFile::Append));
    QVERIFY(file.write("line\n") > 0);
    file.close();

    mRepo->index().setStaged({"test"}, true);
    QVERIFY(mRepo->commit(message));
  }

  // The index is only filled by the external indexer process.
  QProcess indexer;
  indexer.setProcessChannelMode(QProcess::ForwardedChannels);
  indexer.start(INDEXER_EXECUTABLE, {mRepo->dir().path()});
  QVERIFY(indexer.waitForFinished());
  QCOMPARE(indexer.exitStatus(), QProcess::NormalExit);
  QCOMPARE(indexer.exitCode(), 0);
}

void TestSearch::commits_data() {
  QTest::addColumn<QString>("query");
  QTest::addColumn<QStringList>("messages");

  const QString changes = "[JD] 1234567 - Changes to something";
  const QString fix = "Fix #445 in 12 places";
  const QString revert = "Revert 3F2A9B1";

  QTest::newRow("word") << "changes" << QStringList{changes};
  QTest::newRow("number") << "1234567" << QStringList{changes};
  QTest::newRow("number in message")
      << "message:1234567" << QStringList{changes};
  QTest::newRow("word and number") << "[jd] 1234567" << QStringList{changes};
  QTest::newRow("word and other number") << "[jd] 445" << QStringList{};
  QTest::newRow("either number")
      << "12 OR 1234567" << QStringList{changes, fix};
  QTest::newRow("part of a number") << "123" << QStringList{};
  QTest::newRow("issue number") << "#445" << QStringList{fix};
  QTest::newRow("starts with a digit") << "3f2a9b1" << QStringList{revert};
  QTest::newRow("number in other field") << "author:445" << QStringList{};
  QTest::newRow("phrase with a number")
      << "\"in 12 places\"" << QStringList{fix};

  const QString today = QDate::currentDate().toString(Index::dateFormat());
  QTest::newRow("date") << "after:2000/01/01"
                        << QStringList{changes, fix, revert};
  QTest::newRow("number and date")
      << QString("445 date:%1").arg(today) << QStringList{fix};
}

void TestSearch::commits() {
  QFETCH(QString, query);
  QFETCH(QStringList, messages);

  QStringList found;
  Index index(mRepo);
  for (const git::Commit &commit : index.commits(query))
    found.append(commit.message());

  // Commits made within the same second have no fixed order.
  found.sort();
  messages.sort();
  QCOMPARE(found, messages);
}

TEST_MAIN(TestSearch)

#include "search.moc"
