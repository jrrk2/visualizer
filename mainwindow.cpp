#include "mainwindow.h"
#include "fitstile.h"
#include <QFileDialog>
#include <QDir>
#include <QGraphicsRectItem>
#include <QGraphicsPixmapItem>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStatusBar>
#include <QDebug>
#include <QApplication>
#include <QComboBox>
#include <QSet>
#include <QMap>
#include <QRegularExpression>
#include <fitsio.h>
#include <cmath>
#include <algorithm>
#include <vector>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , selectedFilter("All Filters")
{
    // Create UI manually since we don't have a .ui file
    QWidget *centralWidget = new QWidget(this);
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);
    
    // Top controls
    QHBoxLayout *topLayout = new QHBoxLayout();
    QPushButton *selectBtn = new QPushButton("Select Directory", this);
    QPushButton *scanBtn = new QPushButton("Scan for FITS Files", this);
    QPushButton *thumbBtn = new QPushButton("Generate Thumbnails", this);
    
    // Filter selection
    QLabel *filterLabel = new QLabel("Filter:", this);
    filterCombo = new QComboBox(this);
    filterCombo->addItem("All Filters");
    filterCombo->setEnabled(false);
    
    topLayout->addWidget(selectBtn);
    topLayout->addWidget(scanBtn);
    topLayout->addWidget(thumbBtn);
    topLayout->addStretch();
    topLayout->addWidget(filterLabel);
    topLayout->addWidget(filterCombo);
    
    QPushButton *exportBtn = new QPushButton("Export Image", this);
    
    scene = new QGraphicsScene(this);
    view = new QGraphicsView(scene, this);
    view->setRenderHint(QPainter::Antialiasing);
    
    layout->addLayout(topLayout);
    layout->addWidget(view);
    layout->addWidget(exportBtn);
    
    setCentralWidget(centralWidget);
    statusBar()->showMessage("Ready");
    
    connect(selectBtn, &QPushButton::clicked, this, &MainWindow::onSelectDirectory);
    connect(scanBtn, &QPushButton::clicked, this, &MainWindow::onScanDirectory);
    connect(thumbBtn, &QPushButton::clicked, this, &MainWindow::visualizeTilesWithThumbnails);
    connect(exportBtn, &QPushButton::clicked, this, &MainWindow::onExportImage);
    connect(filterCombo, QOverload<const QString &>::of(&QComboBox::currentTextChanged),
            this, &MainWindow::onFilterChanged);
    
    resize(1024, 768);
}

MainWindow::~MainWindow()
{
}

void MainWindow::onSelectDirectory()
{
    currentDirectory = QFileDialog::getExistingDirectory(
        this, "Select Directory to Scan", QDir::homePath());
    
    if (!currentDirectory.isEmpty()) {
        statusBar()->showMessage("Selected: " + currentDirectory);
    }
}

void MainWindow::onScanDirectory()
{
    if (currentDirectory.isEmpty()) {
        QMessageBox::warning(this, "Warning", "Please select a directory first");
        return;
    }
    
    qDebug() << "Starting scan of directory:" << currentDirectory;
    tiles.clear();
    scanDirectoryRecursive(currentDirectory);
    
    qDebug() << "Scan complete. Found" << tiles.size() << "FITS files with valid WCS";
    
    // Build filter list with enhanced names
    QMap<QString, QString> filterDisplayNames; // original -> display name
    QSet<QString> filters;
    
    for (const FitsTile &tile : tiles) {
        if (!tile.filter.isEmpty()) {
            filters.insert(tile.filter);
            qDebug() << "  Found filter:" << tile.filter << "in" << tile.filename;
        }
    }
    
    qDebug() << "Total unique filters found:" << filters.size();
    
    // Create display names for each filter
    for (const QString &filter : filters) {
        filterDisplayNames[filter] = createFilterDisplayName(filter);
    }
    
    // Update filter combo box
    filterCombo->clear();
    filterCombo->addItem("All Filters");
    
    QStringList filterList = filters.values();
    std::sort(filterList.begin(), filterList.end());
    
    for (const QString &filter : filterList) {
        QString displayName = filterDisplayNames[filter];
        filterCombo->addItem(displayName, filter); // Store original as data
    }
    filterCombo->setEnabled(true); // Always enable if we have tiles
    
    QString filterInfo;
    for (const QString &filter : filterList) {
        int count = 0;
        for (const FitsTile &tile : tiles) {
            if (tile.filter == filter) count++;
        }
        filterInfo += QString("%1: %2 tiles\n")
            .arg(filterDisplayNames[filter])
            .arg(count);
    }
    
    statusBar()->showMessage(QString("Found %1 FITS files").arg(tiles.size()));
    
    if (tiles.isEmpty()) {
        QMessageBox::information(this, "Scan Complete", 
            "No FITS files with valid WCS data found.\nCheck the debug console for details.");
    } else {
        QString msg = QString("Found %1 FITS files\n\nFilters found:\n%2")
            .arg(tiles.size()).arg(filterInfo.isEmpty() ? "No filter information available" : filterInfo);
        QMessageBox::information(this, "Scan Complete", msg);
        visualizeTiles();
    }
}

void MainWindow::scanDirectoryRecursive(const QString &path)
{
    qDebug() << "Scanning directory:" << path;
    QDir dir(path);
    
    if (!dir.exists()) {
        qDebug() << "  Directory does not exist!";
        return;
    }
    
    QStringList filters;
    filters << "*.fits" << "*.fit" << "*.fts" << "*.FITS" << "*.FIT";
    
    // Scan files in current directory
    QStringList files = dir.entryList(filters, QDir::Files);
    qDebug() << "  Found" << files.size() << "FITS files in this directory";
    
    for (const QString &file : files) {
        QString fullPath = dir.absoluteFilePath(file);
        qDebug() << "    Processing:" << fullPath;
        FitsTile tile;
        if (readFitsWCS(fullPath, tile)) {
            tiles.append(tile);
            qDebug() << "      SUCCESS - RA:" << tile.ra << "Dec:" << tile.dec 
                     << "Size:" << tile.width << "x" << tile.height;
        } else {
            qDebug() << "      FAILED - Could not read WCS data";
        }
    }
    
    // Recursively scan subdirectories
    QStringList subdirs = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    qDebug() << "  Found" << subdirs.size() << "subdirectories";
    for (const QString &subdir : subdirs) {
        scanDirectoryRecursive(dir.absoluteFilePath(subdir));
    }
}

bool MainWindow::readFitsImage(const QString &filepath, QImage &thumbnail, int maxSize)
{
    fitsfile *fptr;
    int status = 0;
    
    // Open FITS file
    if (fits_open_file(&fptr, filepath.toStdString().c_str(), READONLY, &status)) {
        return false;
    }
    
    // Try to move to SCI extension first
    int hdutype;
    if (fits_movnam_hdu(fptr, IMAGE_HDU, (char*)"SCI", 1, &status) != 0) {
        status = 0;
        fits_movabs_hdu(fptr, 1, &hdutype, &status);
    }
    
    // Get image dimensions
    int naxis;
    long naxes[2];
    fits_get_img_dim(fptr, &naxis, &status);
    fits_get_img_size(fptr, 2, naxes, &status);
    
    if (status != 0 || naxis < 2) {
        fits_close_file(fptr, &status);
        return false;
    }
    
    long width = naxes[0];
    long height = naxes[1];
    
    // Calculate downsample factor to create thumbnail
    int downsample = std::max(1, (int)std::max(width / maxSize, height / maxSize));
    int thumbWidth = (int)(width / downsample);
    int thumbHeight = (int)(height / downsample);
    
    // Allocate memory for downsampled image
    std::vector<float> imageData(thumbWidth * thumbHeight);
    
    // Read downsampled image data
    long fpixel[2] = {1, 1};
    long inc[2] = {downsample, downsample};
    long lpixel[2] = {width, height};
    
    fits_read_subset(fptr, TFLOAT, fpixel, lpixel, inc, 
                     NULL, imageData.data(), NULL, &status);
    
    if (status != 0) {
        fits_close_file(fptr, &status);
        return false;
    }
    
    // Find min/max for scaling (use percentiles for better contrast)
    std::vector<float> sorted;
    sorted.reserve(imageData.size());
    
    // Remove NaN and infinite values before sorting
    for (float val : imageData) {
        if (std::isfinite(val)) {
            sorted.push_back(val);
        }
    }
    
    if (sorted.empty()) {
        fits_close_file(fptr, &status);
        return false;
    }
    
    std::sort(sorted.begin(), sorted.end());
    float vmin = sorted[sorted.size() * 0.01]; // 1st percentile
    float vmax = sorted[sorted.size() * 0.99]; // 99th percentile
    
    // Create QImage
    thumbnail = QImage(thumbWidth, thumbHeight, QImage::Format_RGB32);
    
    for (int y = 0; y < thumbHeight; y++) {
        for (int x = 0; x < thumbWidth; x++) {
            float val = imageData[y * thumbWidth + x];
            // Scale to 0-255
            int intensity = std::max(0, std::min(255, 
                (int)(255.0 * (val - vmin) / (vmax - vmin))));
            thumbnail.setPixel(x, thumbHeight - 1 - y, qRgb(intensity, intensity, intensity));
        }
    }
    
    fits_close_file(fptr, &status);
    return true;
}


void MainWindow::onFilterChanged(const QString &filter)
{
    // Get the original filter code from the combo box data
    int index = filterCombo->currentIndex();
    if (index == 0) {
        // "All Filters" selected
        selectedFilter = "All Filters";
    } else {
        selectedFilter = filterCombo->itemData(index).toString();
    }
    
    qDebug() << "Filter changed to:" << selectedFilter << "(display:" << filter << ")";
    
    // Regenerate thumbnails with new filter if tiles exist
    if (!tiles.isEmpty() && scene->items().count() > 0) {
        visualizeTilesWithThumbnails();
    }
}

QString MainWindow::createFilterDisplayName(const QString &filterCode)
{
    // Parse HST filter codes to extract wavelength and create descriptive names
    struct FilterInfo {
        int wavelength;  // in nm
        QString color;
        QString band;
        bool isNarrow;
    };
    
    QMap<QString, FilterInfo> filterDatabase;
    
    // HST ACS/WFC common filters
    filterDatabase["F435W"] = {435, "Blue", "B", false};
    filterDatabase["F475W"] = {475, "Blue", "g", false};
    filterDatabase["F555W"] = {555, "Green", "V", false};
    filterDatabase["F606W"] = {606, "Orange", "Wide V", false};
    filterDatabase["F625W"] = {625, "Red", "r", false};
    filterDatabase["F775W"] = {775, "Near-IR", "i", false};
    filterDatabase["F814W"] = {814, "Near-IR", "I", false};
    filterDatabase["F850LP"] = {850, "Near-IR", "z", false};
    
    // Narrow band filters
    filterDatabase["F658N"] = {658, "Red", "H-alpha", true};
    filterDatabase["F502N"] = {502, "Green", "[OIII]", true};
    filterDatabase["F660N"] = {660, "Red", "H-alpha", true};
    
    // Check if we have this filter in our database
    if (filterDatabase.contains(filterCode)) {
        FilterInfo info = filterDatabase[filterCode];
        QString bandwidth = info.isNarrow ? "narrow" : "wide";
        return QString("%1 %2nm - %3 (%4)")
            .arg(info.color)
            .arg(info.wavelength)
            .arg(info.band)
            .arg(bandwidth);
    }
    
    // Try to parse generic filter format (e.g., F606W, F658N)
    QRegularExpression rx("F(\\d+)(W|N|LP|M)");
    QRegularExpressionMatch match = rx.match(filterCode);
    
    if (match.hasMatch()) {
        int wavelength = match.captured(1).toInt();
        QString type = match.captured(2);
        bool isNarrow = (type == "N");
        bool isLongPass = (type == "LP");
        
        // Determine color from wavelength
        QString color;
        if (wavelength < 450) color = "Violet";
        else if (wavelength < 495) color = "Blue";
        else if (wavelength < 570) color = "Green";
        else if (wavelength < 590) color = "Yellow";
        else if (wavelength < 620) color = "Orange";
        else if (wavelength < 750) color = "Red";
        else color = "Near-IR";
        
        QString bandwidth;
        if (isNarrow) bandwidth = "narrow (~3nm)";
        else if (isLongPass) bandwidth = "long-pass";
        else bandwidth = "wide (~100nm)";
        
        return QString("%1 %2nm (%3)")
            .arg(color)
            .arg(wavelength)
            .arg(bandwidth);
    }
    
    // Fallback: return original code if we can't parse it
    return filterCode;
}

void MainWindow::calculateBounds(double &minRA, double &maxRA, double &minDec, double &maxDec)
{
    if (tiles.isEmpty()) return;
    
    minRA = tiles[0].ra - tiles[0].width / 2.0;
    maxRA = tiles[0].ra + tiles[0].width / 2.0;
    minDec = tiles[0].dec - tiles[0].height / 2.0;
    maxDec = tiles[0].dec + tiles[0].height / 2.0;
    
    for (const FitsTile &tile : tiles) {
        double left = tile.ra - tile.width / 2.0;
        double right = tile.ra + tile.width / 2.0;
        double bottom = tile.dec - tile.height / 2.0;
        double top = tile.dec + tile.height / 2.0;
        
        minRA = std::min(minRA, left);
        maxRA = std::max(maxRA, right);
        minDec = std::min(minDec, bottom);
        maxDec = std::max(maxDec, top);
    }
}

void MainWindow::visualizeTiles()
{
    scene->clear();
    
    double minRA, maxRA, minDec, maxDec;
    calculateBounds(minRA, maxRA, minDec, maxDec);
    
    double raRange = maxRA - minRA;
    double decRange = maxDec - minDec;
    
    if (raRange <= 0 || decRange <= 0) return;
    
    // Scale to fit 1000x1000 pixel canvas
    double scale = 1000.0 / std::max(raRange, decRange);
    
    for (const FitsTile &tile : tiles) {
        double x = (tile.ra - tile.width / 2.0 - minRA) * scale;
        double y = (maxDec - (tile.dec + tile.height / 2.0)) * scale;
        double w = tile.width * scale;
        double h = tile.height * scale;
        
        QGraphicsRectItem *rect = scene->addRect(x, y, w, h, 
            QPen(Qt::blue, 2), QBrush(Qt::transparent));
        rect->setToolTip(QFileInfo(tile.filename).fileName());
        
        // Add label
        QGraphicsTextItem *text = scene->addText(QFileInfo(tile.filename).baseName());
        text->setPos(x + 5, y + 5);
        text->setScale(0.5);
    }
    
    view->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
}

void MainWindow::onExportImage()
{
    QString filename = QFileDialog::getSaveFileName(
        this, "Export Image", QDir::homePath(), "PNG Image (*.png)");
    
    if (filename.isEmpty()) return;
    
    QImage image(scene->sceneRect().size().toSize(), QImage::Format_ARGB32);
    image.fill(Qt::white);
    
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    scene->render(&painter);
    
    image.save(filename);
    statusBar()->showMessage("Image exported: " + filename);
}

void MainWindow::visualizeTilesWithThumbnails()
{
    if (tiles.isEmpty()) {
        QMessageBox::information(this, "No Data", "Please scan for FITS files first.");
        return;
    }
    
    scene->clear();
    statusBar()->showMessage("Generating thumbnails...");
    
    // Filter tiles based on selection
    QVector<FitsTile> tilesToShow;
    if (selectedFilter == "All Filters") {
        tilesToShow = tiles;
    } else {
        for (const FitsTile &tile : tiles) {
            if (tile.filter == selectedFilter) {
                tilesToShow.append(tile);
            }
        }
    }
    
    if (tilesToShow.isEmpty()) {
        QMessageBox::information(this, "No Data", 
            QString("No tiles found with filter: %1").arg(selectedFilter));
        return;
    }
    
    double minRA, maxRA, minDec, maxDec;
    
    // Calculate bounds based on WCS corners of filtered tiles
    bool first = true;
    for (const FitsTile &tile : tilesToShow) {
        if (!tile.wcs) continue;
        
        // Get all four corners using WCS
        double corners[8]; // 4 corners * 2 coords
        double pixcrd[8] = {1, 1,  // bottom-left
                           (double)tile.pixelWidth, 1,  // bottom-right
                           (double)tile.pixelWidth, (double)tile.pixelHeight,  // top-right
                           1, (double)tile.pixelHeight};  // top-left
        double imgcrd[8], phi[4], theta[4];
        int stat[4];
        
        wcsp2s(tile.wcs, 4, 2, pixcrd, imgcrd, phi, theta, corners, stat);
        
        for (int i = 0; i < 4; i++) {
            double ra = corners[i*2];
            double dec = corners[i*2+1];
            
            if (first) {
                minRA = maxRA = ra;
                minDec = maxDec = dec;
                first = false;
            } else {
                minRA = std::min(minRA, ra);
                maxRA = std::max(maxRA, ra);
                minDec = std::min(minDec, dec);
                maxDec = std::max(maxDec, dec);
            }
        }
    }
    
    double raRange = maxRA - minRA;
    double decRange = maxDec - minDec;
    
    if (raRange <= 0 || decRange <= 0) return;
    
    // Scale to fit canvas - degrees to pixels on screen
    double scale = 1000.0 / std::max(raRange, decRange);
    
    int processedCount = 0;
    for (const FitsTile &tile : tilesToShow) {
        if (!tile.wcs) continue;
        
        // Get the four corners in celestial coordinates
        double pixcrd[8] = {1, 1,  
                           (double)tile.pixelWidth, 1,  
                           (double)tile.pixelWidth, (double)tile.pixelHeight,  
                           1, (double)tile.pixelHeight};
        double imgcrd[8], corners[8], phi[4], theta[4];
        int stat[4];
        
        wcsp2s(tile.wcs, 4, 2, pixcrd, imgcrd, phi, theta, corners, stat);
        
        // Transform corners to screen coordinates
        QPolygonF polygon;
        for (int i = 0; i < 4; i++) {
            double ra = corners[i*2];
            double dec = corners[i*2+1];
            double x = (ra - minRA) * scale;
            double y = (maxDec - dec) * scale;
            polygon << QPointF(x, y);
        }
        
        // Get bounding rect for thumbnail placement
        QRectF bounds = polygon.boundingRect();
        
        // Calculate actual pixel scale for this tile
        double pixelScaleRA = tile.width / tile.pixelWidth;  // degrees per pixel
        double pixelScaleDec = tile.height / tile.pixelHeight;
        double pixelScaleArcsec = std::max(pixelScaleRA, pixelScaleDec) * 3600.0; // arcsec/pixel
        
        // Try to load thumbnail
        QImage thumbnail;
        if (readFitsImage(tile.filename, thumbnail)) {
            // Create a transformed pixmap that matches WCS orientation
            QPixmap pixmap = QPixmap::fromImage(thumbnail);
            
            // Calculate transformation from image space to world space
            QTransform transform;
            
            // Map image corners to polygon corners
            QPolygonF imageRect;
            imageRect << QPointF(0, 0) 
                     << QPointF(thumbnail.width(), 0)
                     << QPointF(thumbnail.width(), thumbnail.height())
                     << QPointF(0, thumbnail.height());
            
            QTransform::quadToQuad(imageRect, polygon, transform);
            
            QGraphicsPixmapItem *pixItem = scene->addPixmap(pixmap);
            pixItem->setTransform(transform);
            pixItem->setToolTip(QString("%1\nFilter: %2\nPixel Scale: %3 arcsec/px\nSize: %4x%5 pixels\nCTYPE: %6, %7")
                .arg(QFileInfo(tile.filename).fileName())
                .arg(tile.filter)
                .arg(pixelScaleArcsec, 0, 'f', 3)
                .arg(tile.pixelWidth)
                .arg(tile.pixelHeight)
                .arg(tile.wcs->ctype[0])
                .arg(tile.wcs->ctype[1]));
            
            // Add border around the WCS footprint
            QColor borderColor = (pixelScaleArcsec > 0.055 || pixelScaleArcsec < 0.045) 
                ? QColor(255, 165, 0, 160)  // Orange for non-standard scale
                : QColor(0, 120, 255, 128);  // Blue for standard scale
            scene->addPolygon(polygon, QPen(borderColor, 2));
        } else {
            // Fallback to polygon if thumbnail fails
            QGraphicsPolygonItem *polyItem = scene->addPolygon(polygon,
                QPen(Qt::blue, 2), QBrush(Qt::transparent));
            polyItem->setToolTip(QString("%1\nFilter: %2\nPixel Scale: %3 arcsec/px")
                .arg(QFileInfo(tile.filename).fileName())
                .arg(tile.filter)
                .arg(pixelScaleArcsec, 0, 'f', 3));
        }
        
        processedCount++;
        if (processedCount % 10 == 0) {
            statusBar()->showMessage(QString("Processing thumbnails... %1/%2")
                .arg(processedCount).arg(tilesToShow.size()));
            QApplication::processEvents();
        }
    }
    
    view->fitInView(scene->sceneRect(), Qt::KeepAspectRatio);
    statusBar()->showMessage(QString("Generated %1 thumbnails (%2)")
        .arg(processedCount).arg(selectedFilter));
}

bool MainWindow::readFitsWCS(const QString &filepath, FitsTile &tile)
{
    fitsfile *fptr;
    int status = 0;
    char card[FLEN_CARD];
    
    qDebug() << "      Attempting to open FITS file...";
    
    // Open FITS file
    if (fits_open_file(&fptr, filepath.toStdString().c_str(), READONLY, &status)) {
        char err_text[FLEN_ERRMSG];
        fits_get_errstatus(status, err_text);
        qDebug() << "      ERROR opening file:" << err_text << "(status:" << status << ")";
        return false;
    }
    
    tile.filename = filepath;
    
    // Read filter from PRIMARY header (before moving to SCI extension)
    char filter1[FLEN_VALUE] = "";
    char filter2[FLEN_VALUE] = "";
    int tempStatus = 0;
    
    fits_read_key(fptr, TSTRING, "FILTER1", filter1, card, &tempStatus);
    tempStatus = 0;
    fits_read_key(fptr, TSTRING, "FILTER2", filter2, card, &tempStatus);
    
    QString f1 = QString(filter1).trimmed();
    QString f2 = QString(filter2).trimmed();
    
    if (!f1.isEmpty() && !f2.isEmpty()) {
        // Combine filters, skip CLEAR
        if (f1.contains("CLEAR", Qt::CaseInsensitive)) {
            tile.filter = f2;
        } else if (f2.contains("CLEAR", Qt::CaseInsensitive)) {
            tile.filter = f1;
        } else {
            tile.filter = f1 + "+" + f2;
        }
        qDebug() << "        Filter from primary: FILTER1=" << f1 << "FILTER2=" << f2 << "=> Combined:" << tile.filter;
    }
    
    // Now try to move to SCI extension for WCS
    int hdutype;
    if (fits_movnam_hdu(fptr, IMAGE_HDU, (char*)"SCI", 1, &status) == 0) {
        qDebug() << "        Found SCI extension, using it for WCS";
        status = 0;
    } else {
        // Reset status and use primary HDU
        status = 0;
        fits_movabs_hdu(fptr, 1, &hdutype, &status);
        qDebug() << "        Using primary HDU";
    }
    
    // Get image dimensions
    int naxis;
    long naxes[2];
    fits_get_img_dim(fptr, &naxis, &status);
    fits_get_img_size(fptr, 2, naxes, &status);
    
    if (status != 0 || naxis < 2) {
        fits_close_file(fptr, &status);
        return false;
    }
    
    tile.pixelWidth = naxes[0];
    tile.pixelHeight = naxes[1];
    
    // Use WCSlib to parse WCS from header
    int nreject, nwcs;
    struct wcsprm *wcs;
    
    status = 0;
    char *header;
    int nkeyrec;
    
    // Read the entire header
    if (fits_hdr2str(fptr, 1, NULL, 0, &header, &nkeyrec, &status)) {
        qDebug() << "        ERROR reading header for WCS";
        fits_close_file(fptr, &status);
        return false;
    }
    
    // Parse WCS using wcspih (parse image header)
    if (wcspih(header, nkeyrec, WCSHDR_all, 2, &nreject, &nwcs, &wcs)) {
        qDebug() << "        ERROR: wcspih failed";
        free(header);
        fits_close_file(fptr, &status);
        return false;
    }
    
    free(header);
    
    if (nwcs == 0) {
        qDebug() << "        ERROR: No WCS found";
        fits_close_file(fptr, &status);
        return false;
    }
    
    qDebug() << "        Found" << nwcs << "WCS structure(s)";
    
    // Set up the first WCS
    if (wcsset(&wcs[0])) {
        qDebug() << "        ERROR: wcsset failed";
        wcsvfree(&nwcs, &wcs);
        fits_close_file(fptr, &status);
        return false;
    }
    
    // Store WCS in tile
    tile.wcs = (struct wcsprm*)malloc(sizeof(struct wcsprm));
    tile.wcs->flag = -1;
    wcscopy(1, &wcs[0], tile.wcs);
    
    // Calculate field center and corners using WCS
    double pixcrd[8], imgcrd[8], world[8], phi[4], theta[4];
    int stat[4];
    
    // Center pixel
    pixcrd[0] = tile.pixelWidth / 2.0;
    pixcrd[1] = tile.pixelHeight / 2.0;
    
    // Corners
    pixcrd[2] = 1;                  // Bottom-left
    pixcrd[3] = 1;
    pixcrd[4] = tile.pixelWidth;    // Bottom-right
    pixcrd[5] = 1;
    pixcrd[6] = tile.pixelWidth;    // Top-right
    pixcrd[7] = tile.pixelHeight;
    
    wcsp2s(tile.wcs, 4, 2, pixcrd, imgcrd, phi, theta, world, stat);
    
    // Center coordinates
    tile.ra = world[0];
    tile.dec = world[1];
    
    // Calculate field size from corners
    double minRA = world[2], maxRA = world[2];
    double minDec = world[3], maxDec = world[3];
    
    for (int i = 1; i < 4; i++) {
        minRA = std::min(minRA, world[i*2]);
        maxRA = std::max(maxRA, world[i*2]);
        minDec = std::min(minDec, world[i*2+1]);
        maxDec = std::max(maxDec, world[i*2+1]);
    }
    
    tile.width = maxRA - minRA;
    tile.height = maxDec - minDec;
    
    // Handle RA wrap around 0/360
    if (tile.width > 180) {
        tile.width = 360 - tile.width;
    }
    
    qDebug() << "        SUCCESS with WCSlib:";
    qDebug() << "          Center: RA=" << tile.ra << "Dec=" << tile.dec;
    qDebug() << "          FOV:" << tile.width << "x" << tile.height << "deg";
    qDebug() << "          CTYPE:" << tile.wcs->ctype[0] << tile.wcs->ctype[1];
    qDebug() << "          CRPIX:" << tile.wcs->crpix[0] << tile.wcs->crpix[1];
    qDebug() << "          CRVAL:" << tile.wcs->crval[0] << tile.wcs->crval[1];
    qDebug() << "          Filter:" << tile.filter;
    
    wcsvfree(&nwcs, &wcs);
    fits_close_file(fptr, &status);
    
    return true;
}
