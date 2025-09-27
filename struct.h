#ifndef STELLINASTRUCT_H
#define STELLINASTRUCT_H

#include <QString>
#include <QJsonObject>
#include <QDateTime>

// Processing modes
enum ProcessingMode {
    MODE_BASIC_PLATESOLVE = 0,
    MODE_DARK_CALIBRATION = 1,
    MODE_ASTROMETRIC_STACKING = 2,
    MODE_FULL_PIPELINE = 3
};

// Stacking parameters - unified structure for both WCS and traditional stacking
struct StackingParams {
    enum CombinationMethod {
        MEAN,
        MEDIAN, 
        WEIGHTED_MEAN,
        SIGMA_CLIPPED_MEAN,
        MINIMUM,
        MAXIMUM
    };
    
    enum RejectionMethod {
        NO_REJECTION,
        SIGMA_CLIPPING,
        PERCENTILE_CLIPPING,
        LINEAR_FIT_CLIPPING
    };
    
    CombinationMethod combination = WEIGHTED_MEAN;
    RejectionMethod rejection = SIGMA_CLIPPING;
    double sigma_low = 3.0;
    double sigma_high = 3.0;
    double percentile_low = 5.0;
    double percentile_high = 95.0;
    bool normalize_exposure = true;
    bool apply_flat_correction = false;
    bool apply_brightness_normalization = false;
    double output_pixel_scale = 0.0;
    int output_width = 0;
    int output_height = 0;
    bool create_weight_map = true;
    bool save_intermediate = false;
    QString output_format = "fits";
};

// Dark frame information
struct DarkFrame {
    QString filepath;
    int exposure;
    int temperature;
    QString binning;
    QString bayerPattern;
    
    DarkFrame() : exposure(0), temperature(0), bayerPattern("RGGB") {}
};

// Stellina image data
struct StellinaImageData {
    QString originalFitsPath;
    QString originalJsonPath;
    QString currentFitsPath;
    QJsonObject metadata;
    double altitude;
    double azimuth;
    QString dateObs;
    bool hasValidCoordinates;
    int exposureSeconds;
    int temperatureKelvin;
    QString binning;
    double calculatedRA;
    double calculatedDec;
    bool hasCalculatedCoords;
    bool isReversedImage;
    QString bayerPattern;
    QString baseName;
    bool hasValidWCS;
    
    StellinaImageData() : altitude(0), azimuth(0), hasValidCoordinates(false), 
                         exposureSeconds(0), temperatureKelvin(284), binning("1x1"),
                         calculatedRA(0), calculatedDec(0), hasCalculatedCoords(false), 
                         isReversedImage(false), bayerPattern("RGGB"), hasValidWCS(false) {}
    
    bool hasPreCalculatedCoords() const {
        return hasCalculatedCoords && calculatedRA != 0.0 && calculatedDec != 0.0;
    }
};

struct StackingCorrectionData {
    QString imageFilename;
    int imageNumber;
    qint64 acqTime;
    double minutesFromStart;
    double stellinaAlt, stellinaAz;
    double correctionX, correctionY, correctionRot;
    int starsUsed;
    QString statusMessage;
    double distanceToCenter;
    bool isValid;
    
    StackingCorrectionData() : imageNumber(0), minutesFromStart(0.0), 
                              stellinaAlt(0), stellinaAz(0),
                              correctionX(0), correctionY(0), correctionRot(0),
                              starsUsed(0), distanceToCenter(0), isValid(false) {}
};

struct ProcessedImageData {
    QString filename;
    int imageNumber;
    double stellinaAlt, stellinaAz;
    double predictedRA, predictedDec;
    double solvedRA, solvedDec;
    QString dateObs;
    QDateTime obsTime;
    double minutesFromStart;
    bool isValid;
    double pixelScale;
    bool hasValidWCS;
    double correctionX;
    double correctionY;
    double correctionRot;
    int starsUsed;
    double distanceToCenter;
    
    ProcessedImageData() : stellinaAlt(0), stellinaAz(0), predictedRA(0), predictedDec(0),
                          solvedRA(0), solvedDec(0), correctionX(0), correctionY(0), 
                          correctionRot(0), starsUsed(0), distanceToCenter(0), 
                          isValid(false), pixelScale(0), hasValidWCS(false) {}
};

struct CoordinateTestCase {
    QString name;
    double lat;
    double lon;
    QString date;
    double julianDay;
    double raOfDate;
    double decOfDate;
    double expectedAz;
    double expectedAlt;
    double siderealTime;
    double hourAngle;
    QString description;
};

struct CoordinateSource {
    enum Type {
        FROM_JSON_ALTAZ,
        FROM_FITS_WCS,
        INVALID
    };
    
    Type type;
    double ra, dec;
    double alt, az;
    QString source_info;
    
    CoordinateSource() : type(INVALID), ra(0), dec(0), alt(0), az(0) {}
};

#endif // STELLINASTRUCT_H
