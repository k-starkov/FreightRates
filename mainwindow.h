#pragma once

#include <QMainWindow>
#include "FreightEngine.h"
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QLabel>
#include <QCheckBox>
#include <QGroupBox>
#include <QVBoxLayout>
#include <QPushButton>
#include <QTabWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QHBoxLayout>

QT_BEGIN_NAMESPACE
namespace Ui {
    class MainWindow;
}
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

//private slots (normal member functions can also be put under 'private:' as well)
private slots:
    void updateQuote();
    void onCustomerChanged(int index);
    void copyQuoteToClipboard();
    void reloadTariffsFromDisk();
    void saveEditedRates();
    void resetCalculator();

private:
    Ui::MainWindow *ui;

    // Tariff State
    QVector<CustomerTariff> tariffs;
    int currentTariffIndex = 0;

    // Inputs
    QComboBox *customerCombo;
    QComboBox *areaCombo;
    QSpinBox *weightSpin;
    QDoubleSpinBox *fuelSpin;
    //Accessorial & Wait Time Inputs
    QGroupBox *accessorialGroup;    //holds the dynamic list of checkboxes
    QVBoxLayout *accessorialLayout;
    QVector<QCheckBox*> accessorialChecks;
    QSpinBox *waitMinutesSpin;

    // Additional Buttons
    QPushButton *copyQuoteBtn;
    QPushButton *resetCalculatorBtn;

    // New Tab Feature
    QTabWidget *tabWidget;
    QPushButton *reloadTariffsBtn;

    // Rate Editor Tab widgets
    QLabel *editingCustomerLabel;
    QDoubleSpinBox *editDefaultFuelSpin;
    QTableWidget *rateTable;
    QPushButton *saveRatesBtn;

    // Outputs
    QLabel *billedWeightLabel;
    QLabel *baseFreightLabel;
    QLabel *fuelLabel;
    QLabel *totalLabel;
    QLabel *accessorialLabel;
    QLabel *waitTimeLabel;
};