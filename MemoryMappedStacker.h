// MemoryMappedStacker.h
#ifndef MEMORYMAPPEDSTACKER_H
#define MEMORYMAPPEDSTACKER_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <opencv2/opencv.hpp>
#include <fitsio.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <vector>
#include <memory>

struct MappedFITSFile {
    int fd = -1;                    // File descriptor
    void* mapped_data = nullptr;    // Memory mapped data
    size_t file_size = 0;          // Total file size
    size_t data_offset = 0;        // Offset to image data in file
    long width = 0;                // Image width
    long height = 0;               // Image height
    int bitpix = 0;                // FITS BITPIX value
    QString filename;              // Original filename
    
    // WCS information
    double crval1 = 0, crval2 = 0; // Reference RA/Dec
    double crpix1 = 0, crpix2 = 0; // Reference pixels
    double cd11 = 0, cd12 = 0, cd21 = 0, cd22 = 0; // CD matrix
    
    ~MappedFITSFile() {
        close();
    }
    
    void close() {
        if (mapped_data != nullptr) {
            munmap(mapped_data, file_size);
            mapped_data = nullptr;
        }
        if (fd != -1) {
            ::close(fd);
            fd = -1;
        }
    }
};

class MemoryMappedStacker : public QObject
{
    Q_OBJECT

public:
    explicit MemoryMappedStacker(QObject* parent = nullptr);
    ~MemoryMappedStacker();
    
    // Configuration
    void setOutputSize(int width, int height);
    void setReferenceCoordinates(double centerRA, double centerDec, double pixelScale);
    void setBitDepth(int bits); // 16 or 32 bit output
    
    // Image management
    bool addImage(const QString& fitsPath);
    void clearImages();
    int getImageCount() const { return m_mappedFiles.size(); }
    void addOutputWCS(fitsfile* fptr);
    // Stacking operations
    bool stackImages(const QString& outputPath);
    bool stackImagesWithWeights(const QString& outputPath, const QString& weightMapPath = QString());
    bool saveStackedImage(const QString& outputPath, 
			  const std::vector<double>& accumulator,
			  const std::vector<int>& countMap);
    
    // Progress and status
    void setProgressCallback(std::function<void(int, const QString&)> callback);
    QString getLastError() const { return m_lastError; }

signals:
    void progressUpdated(int percentage, const QString& message);
    void stackingComplete(bool success, const QString& outputPath);

private:
    // Core implementation
    bool mapFITSFile(const QString& path, std::shared_ptr<MappedFITSFile>& mappedFile);
    bool readFITSHeader(const QString& path, MappedFITSFile& file);
    size_t calculateDataOffset(const QString& path);
    
    // Pixel access with memory mapping
    template<typename T>
    T getPixelValue(const MappedFITSFile& file, long x, long y) const;
    
    // Coordinate transformation
    bool worldToPixel(const MappedFITSFile& file, double ra, double dec, double& px, double& py) const;
    bool pixelToWorld(const MappedFITSFile& file, double px, double py, double& ra, double& dec) const;
    
    // Stacking algorithms
    bool stackWithAlignment();
    bool accumulatePixel(long outputX, long outputY, const MappedFITSFile& file, 
                        std::vector<double>& accumulator, std::vector<int>& countMap);
    
    void reportProgress(int percentage, const QString& message);
    void setError(const QString& error);

private:
    std::vector<std::shared_ptr<MappedFITSFile>> m_mappedFiles;
    
    // Output configuration
    int m_outputWidth = 4096;
    int m_outputHeight = 4096;
    int m_outputBitDepth = 16;
    
    // Reference WCS (for output image)
    double m_refRA = 0.0;
    double m_refDec = 0.0; 
    double m_refPixelScale = 1.0; // arcsec/pixel
    
    // Progress tracking
    std::function<void(int, const QString&)> m_progressCallback;
    QString m_lastError;
};

#endif // MEMORYMAPPEDSTACKER_H
