//
//          Copyright (c) 2026, Gittyup Community
//
// This software is licensed under the MIT License. The LICENSE.md file
// describes the conditions under which this software may be distributed.
//

#include "Test.h"
#include "dialogs/TagDialog.h"
#include <QCheckBox>
#include <QLineEdit>
#include <QTextEdit>

using namespace Test;
using namespace QTest;

class TestTagDialog : public QObject {
  Q_OBJECT

private slots:
  void messageOnlyIfAnnotated();
};

void TestTagDialog::messageOnlyIfAnnotated() {
  ScratchRepository repo;
  TagDialog *dialog = new TagDialog(repo, "0123456");

  QCheckBox *annotated = nullptr;
  for (QCheckBox *box : dialog->findChildren<QCheckBox *>()) {
    if (box->text() == "Annotated")
      annotated = box;
  }

  QLineEdit *name = dialog->findChild<QLineEdit *>();
  QTextEdit *message = dialog->findChild<QTextEdit *>();
  QVERIFY(annotated && name && message);

  // An annotated tag has the message that is written for it.
  name->setText("v1.0");
  annotated->setChecked(true);
  message->setPlainText("Version 1.0");
  QCOMPARE(dialog->message(), QString("Version 1.0"));

  // Without the box checked the tag is a lightweight one, even if a message
  // was written before: a tag is created as an annotated one whenever it gets
  // a message.
  annotated->setChecked(false);
  QVERIFY(!message->isEnabled());
  QCOMPARE(dialog->name(), QString("v1.0"));
  QCOMPARE(dialog->message(), QString());

  // The text is kept in case the box is checked again.
  annotated->setChecked(true);
  QCOMPARE(dialog->message(), QString("Version 1.0"));

  delete dialog;
}

TEST_MAIN(TestTagDialog)

#include "tag_dialog.moc"
