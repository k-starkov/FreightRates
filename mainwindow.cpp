#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <QFormLayout>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    //ui->setupUi(this);

    // Load tariff & set window properties:
    setWindowTitle("Freight Rates & Surcharge Calculator");
    currentTariff = FreightEngine::sampleMtaTariff();

    // Create the central container & 'QFormLayout'
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QFormLayout *layout = new QFormLayout(central);

    // Create and configure inputs (areaCombo, weightSpin, fuelSpin)
    areaCombo = new QComboBox(this);
    for (const auto &zone : currentTariff.zones) {
        areaCombo->addItem(zone.zoneName);
    }

    weightSpin = new QSpinBox(this);
    weightSpin->setRange(1, 50000);
    weightSpin->setSuffix(" lbs");
    weightSpin->setValue(5000);

    fuelSpin = new QDoubleSpinBox(this);
    fuelSpin->setRange(0.0, 100.0);
    fuelSpin->setDecimals(0);
    fuelSpin->setSuffix(" %");
    fuelSpin->setValue(currentTariff.defaultFuelRate * 100.0);

    // Create ouput QLabel's and add every row to layout:
    billedWeightLabel = new QLabel("$0.00", this);
    baseFreightLabel = new QLabel("$0.00", this);
    fuelLabel = new QLabel("$0.00", this);
    totalLabel = new QLabel("$0.00", this);

    // add input rows to QFormLayout
    layout->addRow("Area:", areaCombo);
    layout->addRow("Shipment Weight:", weightSpin);
    layout->addRow("Fuel Surcharge:", fuelSpin);
    
    // add output rows to QFormLayout
    layout->addRow("Billed Weight:", billedWeightLabel);
    layout->addRow("Base Freight:", baseFreightLabel);
    layout->addRow("Fuel Surcharge:", fuelLabel);
    layout->addRow("Total Charges:", totalLabel);

    // Connect the signals & trigger the first calculation:
    connect(areaCombo, &QComboBox::currentIndexChanged, this, &MainWindow::updateQuote);
    connect(weightSpin, &QSpinBox::valueChanged, this, &MainWindow::updateQuote);
    connect(fuelSpin, &QDoubleSpinBox::valueChanged, this, &MainWindow::updateQuote);

    updateQuote();
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::updateQuote() {
    int index = areaCombo->currentIndex();
    // guard out of bounds
    if (index < 0 || index > currentTariff.zones.size()) {
        return;
    }

    // call engine
    QuoteResult res = FreightEngine::calculateQuote(
        currentTariff,
        currentTariff.zones[index],
        weightSpin->value(),
        fuelSpin->value() / 100.0
    );

    // check if billed weight = actual weight
    QString billedText = QString("%1 lbs").arg(res.billedWeightLbs);
    if (res.billedWeightLbs > weightSpin->value()) {
        billedText += " (Deficit Weight)";
    }

    // update 4 labels
    // NOTE: 0 = no extra padding, 'f' = fixed point = precision 2
    billedWeightLabel->setText(billedText);
    baseFreightLabel->setText(QString("$%1").arg(res.baseFreightCharge, 0, 'f', 2));
    fuelLabel->setText(QString("$%1").arg(res.fuelSurcharge, 0, 'f', 2));
    totalLabel->setText(QString("$%1").arg(res.grandTotal, 0, 'f', 2));

}