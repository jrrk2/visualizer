// MemoryMappedStacker.cpp
#include "MemoryMappedStacker.h"
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <cmath>
#include <algorithm>

MemoryMappedStacker::MemoryMappedStacker(QObject* parent)
    : QObject(parent)
{
}

MemoryMappedStacker::~MemoryMappedStacker()
{
    clearImages();
}

void MemoryMappedStacker::setOutputSize(int width, int height)
{
    m_outputWidth = width;
    m_outputHeight = height;
}

void MemoryMappedStacker::setReferenceCoordinates(double centerRA, double centerDec, double pixelScale)
{
    m_refRA = centerRA;
    m_refDec = centerDec;
    m_refPixelScale = pixelScale;
}

void MemoryMappedStacker::setBitDepth(int bits)
{
    if (bits == 16 || bits == 32) {
        m_outputBitDepth = bits;
    }
}

bool MemoryMappedStacker::addImage(const QString& fitsPath)
{
    if (!QFile::exists(fitsPath)) {
        setError(QString("File does not exist: %1").arg(fitsPath));
        return false;
    }
    
    auto mappedFile = std::make_shared<MappedFITSFile>();
    
    if (!mapFITSFile(fitsPath, mappedFile)) {
        return false;
    }
    
    m_mappedFiles.push_back(mappedFile);
    reportProgress(-1, QString("Mapped file %1 (%2x%3)")
                   .arg(QFileInfo(fitsPath).fileName())
                   .arg(mappedFile->width)
                   .arg(mappedFile->height));
    
    return true;
}

bool MemoryMappedStacker::mapFITSFile(const QString& path, std::shared_ptr<MappedFITSFile>& mappedFile)
{
    mappedFile->filename = path;
    
    // First, read FITS header to get image info
    if (!readFITSHeader(path, *mappedFile)) {
        return false;
    }
    
    // Open file for memory mapping
    mappedFile->fd = open(path.toLocal8Bit().constData(), O_RDONLY);
    if (mappedFile->fd == -1) {
        setError(QString("Cannot open file for memory mapping: %1").arg(path));
        return false;
    }
    
    // Get file size
    struct stat sb;
    if (fstat(mappedFile->fd, &sb) == -1) {
        setError(QString("Cannot stat file: %1").arg(path));
        return false;
    }
    mappedFile->file_size = sb.st_size;
    
    // Memory map the entire file
    mappedFile->mapped_data = mmap(nullptr, mappedFile->file_size, 
                                  PROT_READ, MAP_PRIVATE, mappedFile->fd, 0);
    
    if (mappedFile->mapped_data == MAP_FAILED) {
        setError(QString("Memory mapping failed for: %1").arg(path));
        mappedFile->mapped_data = nullptr;
        return false;
    }
    
    // Calculate offset to image data (skip FITS headers)
    mappedFile->data_offset = calculateDataOffset(path);
    
    return true;
}

bool MemoryMappedStacker::readFITSHeader(const QString& path, MappedFITSFile& file)
{
    fitsfile* fptr = nullptr;
    int status = 0;
    
    // Open FITS file to read header information
    QByteArray pathBytes = path.toLocal8Bit();
    if (fits_open_file(&fptr, pathBytes.constData(), READONLY, &status)) {
        setError(QString("Cannot open FITS file for header reading: %1 (status: %2)").arg(path).arg(status));
        return false;
    }
    
    // Get image dimensions
    long naxes[2];
    if (fits_get_img_size(fptr, 2, naxes, &status)) {
        fits_close_file(fptr, &status);
        setError(QString("Cannot read image dimensions: %1").arg(path));
        return false;
    }
    
    file.width = naxes[0];
    file.height = naxes[1];
    
    // Get BITPIX
    if (fits_get_img_type(fptr, &file.bitpix, &status)) {
        fits_close_file(fptr, &status);
        setError(QString("Cannot read BITPIX: %1").arg(path));
        return false;
    }
    
    // Read WCS keywords
    double dval;
    
    // CRVAL keywords (reference coordinates)
    if (fits_read_key(fptr, TDOUBLE, "CRVAL1", &dval, nullptr, &status) == 0) {
        file.crval1 = dval;
        status = 0;
    }
    if (fits_read_key(fptr, TDOUBLE, "CRVAL2", &dval, nullptr, &status) == 0) {
        file.crval2 = dval;
        status = 0;
    }
    
    // CRPIX keywords (reference pixels)
    if (fits_read_key(fptr, TDOUBLE, "CRPIX1", &dval, nullptr, &status) == 0) {
        file.crpix1 = dval;
        status = 0;
    }
    if (fits_read_key(fptr, TDOUBLE, "CRPIX2", &dval, nullptr, &status) == 0) {
        file.crpix2 = dval;
        status = 0;
    }
    
    // CD matrix keywords
    if (fits_read_key(fptr, TDOUBLE, "CD1_1", &dval, nullptr, &status) == 0) {
        file.cd11 = dval;
        status = 0;
    }
    if (fits_read_key(fptr, TDOUBLE, "CD1_2", &dval, nullptr, &status) == 0) {
        file.cd12 = dval;
        status = 0;
    }
    if (fits_read_key(fptr, TDOUBLE, "CD2_1", &dval, nullptr, &status) == 0) {
        file.cd21 = dval;
        status = 0;
    }
    if (fits_read_key(fptr, TDOUBLE, "CD2_2", &dval, nullptr, &status) == 0) {
        file.cd22 = dval;
        status = 0;
    }
    
    fits_close_file(fptr, &status);
    return true;
}

size_t MemoryMappedStacker::calculateDataOffset(const QString& path)
{
    // FITS files have 2880-byte header blocks
    // We need to skip all header blocks to get to image data
    
    fitsfile* fptr = nullptr;
    int status = 0;
    
    QByteArray pathBytes = path.toLocal8Bit();
    if (fits_open_file(&fptr, pathBytes.constData(), READONLY, &status)) {
        return 0;
    }
    
    // Get the data start position
    long datastart;
    long gcount;
    if (fits_get_hduaddr(fptr, nullptr, &datastart, &gcount, &status) == 0) {
        fits_close_file(fptr, &status);
        return static_cast<size_t>(datastart);
    }
    
    fits_close_file(fptr, &status);
    
    // Fallback: assume standard FITS header (usually 2880 bytes)
    return 2880;
}

template<typename T>
T MemoryMappedStacker::getPixelValue(const MappedFITSFile& file, long x, long y) const
{
    if (x < 0 || x >= file.width || y < 0 || y >= file.height) {
        return T(0);
    }
    
    // Calculate pixel offset in the memory mapped data
    size_t pixelIndex = y * file.width + x;
    size_t pixelOffset = file.data_offset + pixelIndex * sizeof(T);
    
    if (pixelOffset + sizeof(T) > file.file_size) {
        return T(0); // Safety check
    }
    
    // Read pixel value directly from memory mapped data
    const T* pixelPtr = reinterpret_cast<const T*>(
        static_cast<const char*>(file.mapped_data) + pixelOffset);
    
    return *pixelPtr;
}

bool MemoryMappedStacker::worldToPixel(const MappedFITSFile& file, double ra, double dec, 
                                       double& px, double& py) const
{
    // Simple TAN projection world-to-pixel transformation
    // This is a basic implementation - you might want to use a more sophisticated WCS library
    
    if (file.cd11 == 0.0 && file.cd22 == 0.0) {
        return false; // No valid WCS
    }
    
    // Convert RA/Dec to radians
    double raRad = ra * M_PI / 180.0;
    double decRad = dec * M_PI / 180.0;
    double crval1Rad = file.crval1 * M_PI / 180.0;
    double crval2Rad = file.crval2 * M_PI / 180.0;
    
    // TAN projection
    double cosDec = cos(decRad);
    double sinDec = sin(decRad);
    double cosCrval2 = cos(crval2Rad);
    double sinCrval2 = sin(crval2Rad);
    double dRA = raRad - crval1Rad;
    
    double denominator = sinDec * sinCrval2 + cosDec * cosCrval2 * cos(dRA);
    if (denominator == 0.0) {
        return false;
    }
    
    double xi = cosDec * sin(dRA) / denominator;
    double eta = (sinDec * cosCrval2 - cosDec * sinCrval2 * cos(dRA)) / denominator;
    
    // Convert to degrees
    xi *= 180.0 / M_PI;
    eta *= 180.0 / M_PI;
    
    // Apply CD matrix inverse
    double det = file.cd11 * file.cd22 - file.cd12 * file.cd21;
    if (det == 0.0) {
        return false;
    }
    
    px = (file.cd22 * xi - file.cd12 * eta) / det + file.crpix1 - 1.0; // Convert to 0-based
    py = (-file.cd21 * xi + file.cd11 * eta) / det + file.crpix2 - 1.0;
    
    return true;
}

bool MemoryMappedStacker::stackImages(const QString& outputPath)
{
    if (m_mappedFiles.empty()) {
        setError("No images loaded for stacking");
        return false;
    }
    
    reportProgress(0, "Starting memory-mapped stacking...");
    
    // Initialize accumulator arrays
    std::vector<double> accumulator(m_outputWidth * m_outputHeight, 0.0);
    std::vector<int> countMap(m_outputWidth * m_outputHeight, 0);
    
    // Stack each image
    for (size_t i = 0; i < m_mappedFiles.size(); ++i) {
        const auto& file = m_mappedFiles[i];
        
        reportProgress((i * 90) / m_mappedFiles.size(), 
                      QString("Stacking image %1/%2: %3")
                      .arg(i + 1).arg(m_mappedFiles.size())
                      .arg(QFileInfo(file->filename).fileName()));
        
        // Process each output pixel
        for (int outY = 0; outY < m_outputHeight; ++outY) {
            for (int outX = 0; outX < m_outputWidth; ++outX) {
                
                // Convert output pixel to world coordinates
                double outRA = m_refRA + (outX - m_outputWidth/2.0) * m_refPixelScale / 3600.0;
                double outDec = m_refDec + (outY - m_outputHeight/2.0) * m_refPixelScale / 3600.0;
                
                // Convert world coordinates to input image pixel coordinates
                double inX, inY;
                if (worldToPixel(*file, outRA, outDec, inX, inY)) {
                    
                    // Check bounds
                    if (inX >= 0 && inX < file->width - 1 && inY >= 0 && inY < file->height - 1) {
                        
                        // Bilinear interpolation for sub-pixel accuracy
                        int x0 = static_cast<int>(floor(inX));
                        int y0 = static_cast<int>(floor(inY));
                        double fx = inX - x0;
                        double fy = inY - y0;
                        
                        // Get the four surrounding pixel values using memory mapping
                        double pixelValue = 0.0;
                        
                        switch (file->bitpix) {
                            case FLOAT_IMG: {
                                float p00 = getPixelValue<float>(*file, x0, y0);
                                float p01 = getPixelValue<float>(*file, x0, y0 + 1);
                                float p10 = getPixelValue<float>(*file, x0 + 1, y0);
                                float p11 = getPixelValue<float>(*file, x0 + 1, y0 + 1);
                                
                                pixelValue = (1-fx)*(1-fy)*p00 + (1-fx)*fy*p01 + fx*(1-fy)*p10 + fx*fy*p11;
                                break;
                            }
                            case SHORT_IMG: {
                                int16_t p00 = getPixelValue<int16_t>(*file, x0, y0);
                                int16_t p01 = getPixelValue<int16_t>(*file, x0, y0 + 1);
                                int16_t p10 = getPixelValue<int16_t>(*file, x0 + 1, y0);
                                int16_t p11 = getPixelValue<int16_t>(*file, x0 + 1, y0 + 1);
                                
                                pixelValue = (1-fx)*(1-fy)*p00 + (1-fx)*fy*p01 + fx*(1-fy)*p10 + fx*fy*p11;
                                break;
                            }
                            case USHORT_IMG: {
                                uint16_t p00 = getPixelValue<uint16_t>(*file, x0, y0);
                                uint16_t p01 = getPixelValue<uint16_t>(*file, x0, y0 + 1);
                                uint16_t p10 = getPixelValue<uint16_t>(*file, x0 + 1, y0);
                                uint16_t p11 = getPixelValue<uint16_t>(*file, x0 + 1, y0 + 1);
                                
                                pixelValue = (1-fx)*(1-fy)*p00 + (1-fx)*fy*p01 + fx*(1-fy)*p10 + fx*fy*p11;
                                break;
                            }
                        }
                        
                        // Accumulate pixel value
                        size_t outIndex = outY * m_outputWidth + outX;
                        accumulator[outIndex] += pixelValue;
                        countMap[outIndex]++;
                    }
                }
            }
        }
    }
    
    reportProgress(90, "Normalizing and saving output...");
    
    // Normalize and save output
    return saveStackedImage(outputPath, accumulator, countMap);
}

bool MemoryMappedStacker::saveStackedImage(const QString& outputPath, 
                                          const std::vector<double>& accumulator,
                                          const std::vector<int>& countMap)
{
    fitsfile* fptr = nullptr;
    int status = 0;
    
    // Create output FITS file
    QString overwritePath = "!" + outputPath;
    QByteArray pathBytes = overwritePath.toLocal8Bit();
    
    if (fits_create_file(&fptr, pathBytes.constData(), &status)) {
        setError(QString("Cannot create output FITS file: %1 (status: %2)").arg(outputPath).arg(status));
        return false;
    }
    
    // Create image HDU
    long naxes[2] = {m_outputWidth, m_outputHeight};
    int bitpix = (m_outputBitDepth == 16) ? USHORT_IMG : FLOAT_IMG;
    
    if (fits_create_img(fptr, bitpix, 2, naxes, &status)) {
        fits_close_file(fptr, &status);
        setError(QString("Cannot create image HDU (status: %1)").arg(status));
        return false;
    }
    
    // Prepare normalized pixel data
    std::vector<float> outputPixels(m_outputWidth * m_outputHeight);
    
    for (int i = 0; i < outputPixels.size(); ++i) {
        if (countMap[i] > 0) {
            outputPixels[i] = static_cast<float>(accumulator[i] / countMap[i]);
        } else {
            outputPixels[i] = 0.0f;
        }
    }
    
    // Write pixel data
    long firstPixel = 1;
    if (fits_write_img(fptr, TFLOAT, firstPixel, outputPixels.size(), 
                      outputPixels.data(), &status)) {
        fits_close_file(fptr, &status);
        setError(QString("Cannot write pixel data (status: %1)").arg(status));
        return false;
    }
    
    // Add WCS headers for output image
    addOutputWCS(fptr);
    
    // Add processing information
    int numImages = m_mappedFiles.size();
    fits_write_key(fptr, TINT, "NSTACKED", &numImages, "Number of stacked images", &status);
    
    char method[] = "MEMORY_MAPPED_WCS_STACK";
    fits_write_key(fptr, TSTRING, "STACKMTH", method, "Stacking method", &status);
    
    fits_close_file(fptr, &status);
    
    reportProgress(100, QString("Stacking complete: %1").arg(QFileInfo(outputPath).fileName()));
    
    return true;
}

void MemoryMappedStacker::addOutputWCS(fitsfile* fptr)
{
    int status = 0;
    
    // Add basic WCS for output image
    double crval1 = m_refRA;
    double crval2 = m_refDec;
    double crpix1 = m_outputWidth / 2.0 + 1.0;  // 1-based FITS pixels
    double crpix2 = m_outputHeight / 2.0 + 1.0;
    double cdelt1 = -m_refPixelScale / 3600.0;  // degrees per pixel, negative for RA
    double cdelt2 = m_refPixelScale / 3600.0;   // degrees per pixel
    
    fits_write_key(fptr, TDOUBLE, "CRVAL1", &crval1, "Reference RA (degrees)", &status);
    fits_write_key(fptr, TDOUBLE, "CRVAL2", &crval2, "Reference Dec (degrees)", &status);
    fits_write_key(fptr, TDOUBLE, "CRPIX1", &crpix1, "Reference pixel X", &status);
    fits_write_key(fptr, TDOUBLE, "CRPIX2", &crpix2, "Reference pixel Y", &status);
    fits_write_key(fptr, TDOUBLE, "CDELT1", &cdelt1, "Pixel scale X (deg/pixel)", &status);
    fits_write_key(fptr, TDOUBLE, "CDELT2", &cdelt2, "Pixel scale Y (deg/pixel)", &status);
    
    char ctype1[] = "RA---TAN";
    char ctype2[] = "DEC--TAN";
    fits_write_key(fptr, TSTRING, "CTYPE1", ctype1, "Coordinate type X", &status);
    fits_write_key(fptr, TSTRING, "CTYPE2", ctype2, "Coordinate type Y", &status);
}

void MemoryMappedStacker::clearImages()
{
    m_mappedFiles.clear();
}

void MemoryMappedStacker::reportProgress(int percentage, const QString& message)
{
    if (m_progressCallback) {
        m_progressCallback(percentage, message);
    }
    emit progressUpdated(percentage, message);
}

void MemoryMappedStacker::setProgressCallback(std::function<void(int, const QString&)> callback)
{
    m_progressCallback = callback;
}

void MemoryMappedStacker::setError(const QString& error)
{
    m_lastError = error;
    qDebug() << "MemoryMappedStacker error:" << error;
}
