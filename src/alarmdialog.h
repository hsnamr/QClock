#ifndef ALARMDIALOG_H
#define ALARMDIALOG_H

#include <QDialog>
#include "alarm.h"

class QCheckBox;
class QDialogButtonBox;
class QLineEdit;
class QTimeEdit;

// Dialog to create or edit a single alarm.
class AlarmDialog : public QDialog
{
    Q_OBJECT

public:
    explicit AlarmDialog(const Alarm &alarm = Alarm(), QWidget *parent = nullptr);
    ~AlarmDialog();

    Alarm alarm() const;

private:
    QTimeEdit *m_timeEdit;
    QLineEdit *m_labelEdit;
    QCheckBox *m_dayChecks[7];
    QCheckBox *m_soundCheck;
};

#endif // ALARMDIALOG_H
