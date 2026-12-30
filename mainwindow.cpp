#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "TariffLoader.h"
#include <QCoreApplication>
#include <QFormLayout>
#include <QApplication>
#include <QClipboard>
#include <QTimer>
#include <QMessageBox>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
        ui(new Ui::MainWindow)
{
    //ui->setupUi(this);

    // Load tariffs & set window properties:
    setWindowTitle("Freight Rates & Surcharge Calculator");
    resize(600, 560);           // sets a comfortable default startup size (w & h, in pixels)
    setMinimumSize(600, 560);   // sets the minimum allowable size

    QString tariffFolder = QCoreApplication::applicationDirPath() + "/tariffs";
    tariffs = TariffLoader::loadAllFromDirectory(tariffFolder);

    // fallback in case tariffs/ folder wasn't found yet
    if (tariffs.isEmpty()) {
        tariffs.append(FreightEngine::sampleStandardTariff());
        tariffs.append(FreightEngine::sampleMileageTariff());
    }

    /* THIS IS FOR A SINGLE TAB FORM ***
    // Create the central container & 'QFormLayout'
    QWidget *central = new QWidget(this);
    setCentralWidget(central);
    QFormLayout *layout = new QFormLayout(central);
    */
   
    // Create two tab pages
    QWidget *calcTab = new QWidget(this);
    QFormLayout *layout = new QFormLayout(calcTab);

    QWidget *editorTab = new QWidget(this);
    QVBoxLayout *editorLayout = new QVBoxLayout(editorTab);

    // Load Customer Tariffs into the ComboBox list
    customerCombo = new QComboBox(this);
    for (const auto &tariff : tariffs) {
        customerCombo->addItem(tariff.customerName);
    }
    reloadTariffsBtn = new QPushButton("Reload", this);

    QHBoxLayout *customerRow = new QHBoxLayout();
    customerRow->addWidget(customerCombo, 1);   // '1' lets dropdown stretch wider than button
    customerRow->addWidget(reloadTariffsBtn);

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
    //layout->addRow("Customer:", customerCombo);
    //layout->addRow("Area:", areaCombo);
    layout->addRow("Customer:", customerRow);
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

    // copy quote & reset calculator push buttons
    copyQuoteBtn = new QPushButton("Copy Quote Summary", this);
    resetCalculatorBtn = new QPushButton("Reset Calculator", this);
    
    QHBoxLayout *actionRow = new QHBoxLayout();
    actionRow->addWidget(copyQuoteBtn, 1);
    actionRow->addWidget(resetCalculatorBtn);
    layout->addRow(actionRow);

    // Build Tab 2 (Manage Rates)
    QFormLayout *editorForm = new QFormLayout();
    editingCustomerLabel = new QLabel("-", this);
    editDefaultFuelSpin = new QDoubleSpinBox(this);
    editDefaultFuelSpin->setRange(0.0, 100.0);
    editDefaultFuelSpin->setDecimals(1);
    editDefaultFuelSpin->setSuffix(" %");

    editorForm->addRow("Editing Customer:", editingCustomerLabel);
    editorForm->addRow("Default Fuel Rate:", editDefaultFuelSpin);

    rateTable = new QTableWidget(this);
    rateTable->horizontalHeader()->setMinimumSectionSize(65);
    rateTable->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    saveRatesBtn = new QPushButton("Save Changes to JSON", this);

    editorLayout->addLayout(editorForm);
    editorLayout->addWidget(rateTable);
    editorLayout->addWidget(saveRatesBtn);

    // Attach both tabs to tabWidget and make tabWidget the central widget
    tabWidget = new QTabWidget(this);
    tabWidget->addTab(calcTab, "Quote Calculator");
    tabWidget->addTab(editorTab, "Manage Rates");
    setCentralWidget(tabWidget);

    // Connect the signals & trigger the first calculation:
    connect(customerCombo, &QComboBox::currentIndexChanged, this, &MainWindow::onCustomerChanged);
    connect(areaCombo, &QComboBox::currentIndexChanged, this, &MainWindow::updateQuote);
    connect(weightSpin, &QSpinBox::valueChanged, this, &MainWindow::updateQuote);
    connect(fuelSpin, &QDoubleSpinBox::valueChanged, this, &MainWindow::updateQuote);
    connect(waitMinutesSpin, &QSpinBox::valueChanged, this, &MainWindow::updateQuote);
    connect(reloadTariffsBtn, &QPushButton::clicked, this, &MainWindow::reloadTariffsFromDisk);
    connect(saveRatesBtn, &QPushButton::clicked, this, &MainWindow::saveEditedRates);
    connect(copyQuoteBtn, &QPushButton::clicked, this, &MainWindow::copyQuoteToClipboard);
    connect(resetCalculatorBtn, &QPushButton::clicked, this, &MainWindow::resetCalculator);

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

    // Populate Tab 2 (Manage Rates) for the selected customer
    editingCustomerLabel->setText(selected.customerName);
    editDefaultFuelSpin->setValue(selected.defaultFuelRate * 100.0);

    int numBreaks = selected.weightBreaks.size();
    rateTable->clear();
    rateTable->setRowCount(selected.zones.size());
    rateTable->setColumnCount(3 + numBreaks);   // Zone + Min + [weightBreaks...] + CAP

    QStringList headers = {"Zone", "Min ($)"};
    for (int wb : selected.weightBreaks) {
        headers << QString("%1#").arg(wb);          // '<<' appends "'wb'#" on to the previous, so 100# 1000# etc...
    }                                               // NOTE: it's common shorthand in Qt documentation for:     'headers.append(QString("%1#").arg(wb))'
    headers << "Cap ($)";                           // appends "Cap ($)" at the end of 'headers' QStringList
    rateTable->setHorizontalHeaderLabels(headers);

    for (int r = 0; r < selected.zones.size(); ++r) {
        const ZoneRate &zone = selected.zones[r];

        // Column 0: Zone Name (read-only)
        // Make the Zone label cell read-only using a bitwise bitmask:
        // - zoneItem->flags() gets the cell's current on/off permission bits (Selectable, Editable, Enabled).
        // - '~Qt::ItemIsEditable' (bitwise NOT) flips all bits so only ItemIsEditable becomes 0.
        // - '&' (bitwise AND) clears just the Editable bit while keeping Selectable and Enabled intact.
        // (Qt 6 shorthand equivalent: zoneItem->flags().setFlag(Qt::ItemIsEditable, false))
        QTableWidgetItem *zoneItem = new QTableWidgetItem(zone.zoneName);
        zoneItem->setFlags(zoneItem->flags() & ~Qt::ItemIsEditable);
        rateTable->setItem(r, 0, zoneItem);

        // Column 1: Min Charge
        rateTable->setItem(r, 1, new QTableWidgetItem(QString::number(zone.minCharge, 'f', 2)));

        // Columns 2 .. (1 + numBreaks): CWT Rates
        for (int b = 0; b < numBreaks && b < zone.cwtRates.size(); ++b) {
            rateTable->setItem(r, 2 + b, new QTableWidgetItem(QString::number(zone.cwtRates[b], 'f', 2)));
        }

        // Last Column: Cap Charge
        rateTable->setItem(r, 2 + numBreaks, new QTableWidgetItem(QString::number(zone.capCharge, 'f', 2)));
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

void MainWindow::reloadTariffsFromDisk() {
    QString tariffFolder = QCoreApplication::applicationDirPath() + "/tariffs";
    QVector<CustomerTariff> fresh = TariffLoader::loadAllFromDirectory(tariffFolder);

    if (fresh.isEmpty()) {
        QMessageBox::warning(this, "Reload Tariffs", "No valid .json files found in tariffs/ folder.");
    }

    int prevIndex = customerCombo->currentIndex();
    tariffs = fresh;

    {
        QSignalBlocker blockCustomer(customerCombo);
        customerCombo->clear();
        for (const auto &t : tariffs) {
            customerCombo->addItem(t.customerName);
        }
    }

    int restoreIndex = (prevIndex >= 0 && prevIndex < tariffs.size()) ? prevIndex : 0;
    customerCombo->setCurrentIndex(restoreIndex);
    onCustomerChanged(restoreIndex);
}

void MainWindow::saveEditedRates() {
    int index = customerCombo->currentIndex();
    if (index < 0 || index >= tariffs.size()) {
        return;
    }

    CustomerTariff &activeTariff = tariffs[index];
    activeTariff.defaultFuelRate = editDefaultFuelSpin->value() / 100.0;

    int numBreaks = activeTariff.weightBreaks.size();
    for (int r = 0; r < activeTariff.zones.size() && r < rateTable->rowCount(); ++r) {
        ZoneRate &zone = activeTariff.zones[r];
        if (auto *minItem = rateTable->item(r, 1)) {
            zone.minCharge = minItem->text().toDouble();
        }
        for (int b = 0; b < numBreaks && b < zone.cwtRates.size(); ++b) {
            if (auto *rateItem = rateTable->item(r, 2 + b)) {
                zone.cwtRates[b] = rateItem->text().toDouble();
            }
        }
        if (auto *capItem = rateTable->item(r, 2 + numBreaks)) {
            zone.capCharge = capItem->text().toDouble();
        }
    }

    if (activeTariff.sourceFilePath.isEmpty()) {
        QMessageBox::information(this, "Fallback Tariff", "Updated in memory (no JSON file path linked)");
    } else if (TariffLoader::saveToFile(activeTariff.sourceFilePath, activeTariff)) {
        QMessageBox::information(this, "Saved", "Saved updated rates to:\n" + activeTariff.sourceFilePath);
    } else {
        QMessageBox::warning(this, "Save Failed", "Could not write to:\n" + activeTariff.sourceFilePath);
    }

    // Refresh Tab 1 calculator immediately with new rates
    onCustomerChanged(index);
}

void MainWindow::resetCalculator() {
    int tariffIndex = customerCombo->currentIndex();
    if (tariffIndex < 0 || tariffIndex >= tariffs.size()) {
        return;
    }

    const CustomerTariff &active = tariffs[tariffIndex];

    {
        QSignalBlocker blockArea(areaCombo);
        if (areaCombo->count() > 0) {
            areaCombo->setCurrentIndex(0);
        }
    }

    {
        QSignalBlocker blockWeight(weightSpin);
        weightSpin->setValue(1000);
    }

    {
        QSignalBlocker blockFuel(fuelSpin);
        fuelSpin->setValue(active.defaultFuelRate * 100.0);
    }

    {
        QSignalBlocker blockWait(waitMinutesSpin);
        waitMinutesSpin->setValue(0);
    }

    for (QCheckBox *checkBox : accessorialChecks) {
        QSignalBlocker blockCheck(checkBox);
        checkBox->setChecked(false);
    }

    updateQuote();
}