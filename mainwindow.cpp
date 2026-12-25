#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFormLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
        ui(new Ui::MainWindow)
{
    //ui->setupUi(this);

    // Load tariffs & set window properties:
    setWindowTitle("Freight Rates & Surcharge Calculator");
    tariffs.append(FreightEngine::sampleMtaTariff());
    tariffs.append(FreightEngine::sampleExpeditorsTariff());

    // Create the central container & 'QFormLayout'
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QFormLayout *layout = new QFormLayout(central);

    // Load Customer Tariffs into the ComboBox list
    customerCombo = new QComboBox(this);
    for (const auto &tariff : tariffs) {
        customerCombo->addItem(tariff.customerName);
    }

    // Create and configure inputs (areaCombo, weightSpin, fuelSpin)
    areaCombo = new QComboBox(this);

    weightSpin = new QSpinBox(this);
    weightSpin->setRange(1, 50000);
    weightSpin->setSuffix(" lbs");
    weightSpin->setValue(5000);

    fuelSpin = new QDoubleSpinBox(this);
    fuelSpin->setRange(0.0, 100.0);
    fuelSpin->setDecimals(0);
    fuelSpin->setSuffix(" %");

    // Create ouput QLabel's and add every row to layout:
    billedWeightLabel = new QLabel("$0.00", this);
    baseFreightLabel = new QLabel("$0.00", this);
    fuelLabel = new QLabel("$0.00", this);
    totalLabel = new QLabel("$0.00", this);

    // add input rows to QFormLayout
    layout->addRow("Customer:", customerCombo);
    layout->addRow("Area:", areaCombo);
    layout->addRow("Shipment Weight:", weightSpin);
    layout->addRow("Fuel Surcharge:", fuelSpin);
    
    // add output rows to QFormLayout
    layout->addRow("Billed Weight:", billedWeightLabel);
    layout->addRow("Base Freight:", baseFreightLabel);
    layout->addRow("Fuel Surcharge:", fuelLabel);
    layout->addRow("Total Charges:", totalLabel);

    // Connect the signals & trigger the first calculation:
    connect(customerCombo, &QComboBox::currentIndexChanged, this, &MainWindow::onCustomerChanged);
    connect(areaCombo, &QComboBox::currentIndexChanged, this, &MainWindow::updateQuote);
    connect(weightSpin, &QSpinBox::valueChanged, this, &MainWindow::updateQuote);
    connect(fuelSpin, &QDoubleSpinBox::valueChanged, this, &MainWindow::updateQuote);

    // Populates Area dropdown, sets default Fuel %, and runs initial updateQuote()
    onCustomerChanged(0);
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::updateQuote() {
    int tariffIndex = customerCombo->currentIndex();
    int areaIndex = areaCombo->currentIndex();

    // guard out of bounds
    if (tariffIndex < 0 || tariffIndex >= tariffs.size()) {
        return;
    }

    const CustomerTariff &activeTariff = tariffs[tariffIndex];

    if (areaIndex < 0 || areaIndex >= activeTariff.zones.size()) {
        return;
    }

    // call engine
    QuoteResult res = FreightEngine::calculateQuote(
        activeTariff,
        activeTariff.zones[areaIndex],
        weightSpin->value(),
        fuelSpin->value() / 100.0
    );

    // check if billed weight = actual weight
    QString billedText = QString("%1 lbs").arg(res.billedWeightLbs);
    if (res.billedWeightLbs > weightSpin->value()) {
        billedText += " (Deficit Weight)";
    }

    QString freightChargeText = QString("%1").arg(res.baseFreightCharge, 0, 'f', 2);
    if (res.hitMinCharge) {
        freightChargeText += " (Mini)";
    } else if (res.hitCapCharge) {
        freightChargeText += " (Cap)";
    }

    // update 4 labels
    // NOTE: 0 = no extra padding, 'f' = fixed point = precision 2
    billedWeightLabel->setText(billedText);
    baseFreightLabel->setText(freightChargeText);
    fuelLabel->setText(QString("$%1").arg(res.fuelSurcharge, 0, 'f', 2));
    totalLabel->setText(QString("$%1").arg(res.grandTotal, 0, 'f', 2));

}

void MainWindow::onCustomerChanged(int index) {
    if (index < 0 || index >= tariffs.size()) {
        return;
    }

    const CustomerTariff &selected = tariffs[index];

    // Use QSignalBlocker on areaCombo and fuelSpin while updating them so they
    // don't trigger redundant updateQuote() calls mid-swap.
    // NOTE: code wrapped in {} is RAII = cleans up automatically when out of scope
    // RAII scope { ... } temporarily mutes widget signals while repopulating:
    // 1. Opening '{': QSignalBlocker constructor mutes signals so clear()/addItem() won't spam updateQuote().
    // 2. Closing '}': Destructor automatically restores signals as soon as the block ends.
    // 3. Safer than manual blockSignals(true/false) because signals always unmute even on early returns.
    //    which can leave your dropdown permanently frozen.
    {
        QSignalBlocker blockArea(areaCombo);
        areaCombo->clear();
        for (const auto &zone : selected.zones) {
            areaCombo->addItem(zone.zoneName);
        }
    }

    {
        QSignalBlocker blockFuel(fuelSpin);
        fuelSpin->setValue(selected.defaultFuelRate * 100);
    }

    updateQuote();
}