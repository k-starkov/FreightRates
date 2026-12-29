#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "TariffLoader.h"
#include <QCoreApplication>
#include <QFormLayout>
#include <QApplication>
#include <QClipboard>
#include <QTimer>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
        ui(new Ui::MainWindow)
{
    //ui->setupUi(this);

    // Load tariffs & set window properties:
    setWindowTitle("Freight Rates & Surcharge Calculator");

    QString tariffFolder = QCoreApplication::applicationDirPath() + "/tariffs";
    tariffs = TariffLoader::loadAllFromDirectory(tariffFolder);

    // fallback in case tariffs/ folder wasn't found yet
    if (tariffs.isEmpty()) {
        tariffs.append(FreightEngine::sampleStandardTariff());
        tariffs.append(FreightEngine::sampleMileageTariff());
    }

    // Create the central container & 'QFormLayout'
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QFormLayout *layout = new QFormLayout(central);

    // Load Customer Tariffs into the ComboBox list
    customerCombo = new QComboBox(this);
    for (const auto &tariff : tariffs) {
        customerCombo->addItem(tariff.customerName);
    }

    // Create and configure inputs (areaCombo, weightSpin, fuelSpin, etc...)
    areaCombo = new QComboBox(this);

    weightSpin = new QSpinBox(this);
    weightSpin->setRange(1, 50000);
    weightSpin->setSuffix(" lbs");
    weightSpin->setValue(1000);

    fuelSpin = new QDoubleSpinBox(this);
    fuelSpin->setRange(0.0, 100.0);
    fuelSpin->setDecimals(0);
    fuelSpin->setSuffix(" %");
    
    waitMinutesSpin = new QSpinBox(this);
    waitMinutesSpin->setRange(0, 600);
    waitMinutesSpin->setSuffix(" mins");

    accessorialGroup = new QGroupBox("Accessorials", this);
    accessorialLayout = new QVBoxLayout(accessorialGroup);

    // Create ouput QLabel's and add every row to layout:
    billedWeightLabel = new QLabel("$0.00", this);
    baseFreightLabel = new QLabel("$0.00", this);
    fuelLabel = new QLabel("$0.00", this);
    totalLabel = new QLabel("$0.00", this);
    accessorialLabel = new QLabel("$0.00", this);
    waitTimeLabel = new QLabel("$0.00", this);

    // add input rows to QFormLayout
    layout->addRow("Customer:", customerCombo);
    layout->addRow("Area:", areaCombo);
    layout->addRow("Shipment Weight:", weightSpin);
    layout->addRow("Fuel Surcharge:", fuelSpin);
    layout->addRow("Wait Time on Site:", waitMinutesSpin);
    layout->addRow(accessorialGroup);

    
    // add output rows to QFormLayout
    layout->addRow("Billed Weight:", billedWeightLabel);
    layout->addRow("Base Freight:", baseFreightLabel);
    layout->addRow("Fuel Surcharge:", fuelLabel);
    layout->addRow("Accessorial Charges:", accessorialLabel);
    layout->addRow("Wait Time:",waitTimeLabel);
    layout->addRow("Total Charges:", totalLabel);

    // copy quote push button
    copyQuoteBtn = new QPushButton("Copy Quote Summary", this);
    layout->addRow(copyQuoteBtn);

    // Connect the signals & trigger the first calculation:
    connect(customerCombo, &QComboBox::currentIndexChanged, this, &MainWindow::onCustomerChanged);
    connect(areaCombo, &QComboBox::currentIndexChanged, this, &MainWindow::updateQuote);
    connect(weightSpin, &QSpinBox::valueChanged, this, &MainWindow::updateQuote);
    connect(fuelSpin, &QDoubleSpinBox::valueChanged, this, &MainWindow::updateQuote);
    connect(waitMinutesSpin, &QSpinBox::valueChanged, this, &MainWindow::updateQuote);
    connect( copyQuoteBtn, &QPushButton::clicked, this, &MainWindow::copyQuoteToClipboard);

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

    // sum all checked accessorial boxes for the active customer
    double accessorialSum = 0.0;
    for (int i = 0; i < accessorialChecks.size() && i < activeTariff.availableAccessorials.size(); ++i) {
        if (accessorialChecks[i]->isChecked()) {
            accessorialSum += FreightEngine::calculateAccessorialCharge(
                activeTariff.availableAccessorials[i],
                weightSpin->value()
            );
        }
    }

    // calculate wait time charge from minutes on site
    double waitCharge = FreightEngine::calculateWaitTimeCharge(
        activeTariff.waitTimeRule,
        waitMinutesSpin->value()
    );

    // call engine
    QuoteResult res = FreightEngine::calculateQuote(
        activeTariff,
        activeTariff.zones[areaIndex],
        weightSpin->value(),
        fuelSpin->value() / 100.0,
        accessorialSum,
        waitCharge
    );

    // update labels
    // check if billed weight = actual weight
    QString billedText = QString("%1 lbs").arg(res.billedWeightLbs);
    if (res.billedWeightLbs > weightSpin->value()) {
        billedText += " (Deficit Weight)";
    }

    QString freightChargeText = QString("$%1").arg(res.baseFreightCharge, 0, 'f', 2);
    if (res.hitMinCharge) {
        freightChargeText += " (Mini)";
    } else if (res.hitCapCharge) {
        freightChargeText += " (Cap)";
    }

    // NOTE: 0 = no extra padding, 'f' = fixed point = precision 2
    billedWeightLabel->setText(billedText);
    baseFreightLabel->setText(freightChargeText);
    fuelLabel->setText(QString("$%1").arg(res.fuelSurcharge, 0, 'f', 2));
    accessorialLabel->setText(QString("$%1").arg(res.accessorialTotal, 0, 'f', 2));
    waitTimeLabel->setText(QString("$%1").arg(res.waitTimeTotal, 0, 'f', 2));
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

    // Clear old checkboxes safely before creating the new customer's list
    for (QCheckBox *checkBox : accessorialChecks) {
        accessorialLayout->removeWidget(checkBox);
        delete checkBox;
    }
    accessorialChecks.clear();

    for (const auto &rule : selected.availableAccessorials) {
        QCheckBox *checkBox = new QCheckBox(rule.name, accessorialGroup);
        accessorialLayout->addWidget(checkBox);
        accessorialChecks.append(checkBox);
        connect(checkBox, &QCheckBox::toggled, this, &MainWindow::updateQuote);
    }

    updateQuote();
}

void MainWindow::copyQuoteToClipboard() {
    // get names of any checked accessorials
    QStringList selectedAccessorials;
    for (QCheckBox *checkBox : accessorialChecks) {
        if (checkBox->isChecked()) {
            selectedAccessorials.append(checkBox->text());
        }
    }
    QString accessorialList = selectedAccessorials.isEmpty() ? "None" : selectedAccessorials.join(", ");

    // format a clean receipt
    QString summary = QString(
        "=== FREIGHT RATE QUOTE ===\n"
        "Customer: %1\n"
        "Zone / Area: %2\n"
        "Actual Weight: %3 lbs\n"
        "Billed Weight: %4\n"
        "Fuel Surcharge (%5%): %6\n"
        "Accessorials (%7): %8\n"
        "Wait Time (%9 mins): %10\n"
        "--------------------------\n"
        "Base Freight: %11\n"
        "TOTAL QUOTE: %12"
    )
    .arg(customerCombo->currentText())  // %1
    .arg(areaCombo->currentText())      // %2
    .arg(weightSpin->value())           // %3
    .arg(billedWeightLabel->text())     // %4
    .arg(fuelSpin->value())             // %5
    .arg(fuelLabel->text())             // %6
    .arg(accessorialList)               // %7
    .arg(accessorialLabel->text())      // %8
    .arg(waitMinutesSpin->value())      // %9
    .arg(waitTimeLabel->text())         // %10
    .arg(baseFreightLabel->text())      // %11
    .arg(totalLabel->text());           // %12

    // copy to Windows clipboard
    QApplication::clipboard()->setText(summary);

    // brief visual confirmation on the button
    copyQuoteBtn->setText("Copied to Clipboard!");
    QTimer::singleShot(1500, this, [this]() {
        copyQuoteBtn->setText("Copy Quote Summary");
    });
}