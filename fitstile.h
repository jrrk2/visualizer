#ifndef FITSTILE_H
#define FITSTILE_H

#include <QString>
#include <cmath>

extern "C" {
    #include <wcslib/wcs.h>
    #include <wcslib/wcshdr.h>
}

// Helper functions for WCS transformations
inline bool wcsPixelToWorld(struct wcsprm *wcs, double px, double py, double &ra, double &dec) {
    if (!wcs) return false;
    
    double pixcrd[2] = {px, py};
    double imgcrd[2], world[2], phi, theta;
    int stat;
    
    if (wcsp2s(wcs, 1, 2, pixcrd, imgcrd, &phi, &theta, world, &stat) != 0) {
        return false;
    }
    
    ra = world[0];
    dec = world[1];
    return true;
}

inline bool wcsWorldToPixel(struct wcsprm *wcs, double ra, double dec, double &px, double &py) {
    if (!wcs) return false;
    
    double world[2] = {ra, dec};
    double pixcrd[2], imgcrd[2], phi, theta;
    int stat;
    
    if (wcss2p(wcs, 1, 2, world, &phi, &theta, imgcrd, pixcrd, &stat) != 0) {
        return false;
    }
    
    px = pixcrd[0];
    py = pixcrd[1];
    return true;
}

inline double wcsGetPixelScale(const struct wcsprm *wcs) {
    if (!wcs) return 0.0;
    
    // Calculate pixel scale from CD matrix
    double cd11 = wcs->cd[0];
    double cd21 = wcs->cd[2];
    
    return std::sqrt(cd11*cd11 + cd21*cd21) * 3600.0; // arcsec/pixel
}

struct FitsTile {
    QString filename;
    double ra;      // Right Ascension (center)
    double dec;     // Declination (center)
    double width;   // Field width in degrees
    double height;  // Field height in degrees
    int pixelWidth;
    int pixelHeight;
    QString filter; // Filter name (e.g., F435W, F606W)
    struct wcsprm *wcs;  // WCS structure - single source of truth
    
    FitsTile() : ra(0), dec(0), width(0), height(0), 
                 pixelWidth(0), pixelHeight(0), wcs(nullptr) {}
    
    ~FitsTile() {
        if (wcs) {
            wcsfree(wcs);
            free(wcs);
        }
    }
    
    // Copy constructor
    FitsTile(const FitsTile& other) : filename(other.filename), 
        ra(other.ra), dec(other.dec), width(other.width), height(other.height),
        pixelWidth(other.pixelWidth), pixelHeight(other.pixelHeight), 
        filter(other.filter), wcs(nullptr) {
        if (other.wcs) {
            wcs = (struct wcsprm*)malloc(sizeof(struct wcsprm));
            wcs->flag = -1;
            wcscopy(1, other.wcs, wcs);
        }
    }
    
    // Assignment operator
    FitsTile& operator=(const FitsTile& other) {
        if (this != &other) {
            filename = other.filename;
            ra = other.ra;
            dec = other.dec;
            width = other.width;
            height = other.height;
            pixelWidth = other.pixelWidth;
            pixelHeight = other.pixelHeight;
            filter = other.filter;
            
            if (wcs) {
                wcsfree(wcs);
                free(wcs);
                wcs = nullptr;
            }
            if (other.wcs) {
                wcs = (struct wcsprm*)malloc(sizeof(struct wcsprm));
                wcs->flag = -1;
                wcscopy(1, other.wcs, wcs);
            }
        }
        return *this;
    }
    
    // Convenience methods using the helper functions
    bool pixelToWorld(double px, double py, double &ra, double &dec) const {
        return wcsPixelToWorld(wcs, px, py, ra, dec);
    }
    
    bool worldToPixel(double ra, double dec, double &px, double &py) const {
        return wcsWorldToPixel(wcs, ra, dec, px, py);
    }
    
    double getPixelScale() const {
        return wcsGetPixelScale(wcs);
    }
    
    // Get corners using WCS
    bool getCorners(double corners[8]) const {
        if (!wcs) return false;
        
        double pixcrd[8] = {1, 1,  
                           (double)pixelWidth, 1,  
                           (double)pixelWidth, (double)pixelHeight,  
                           1, (double)pixelHeight};
        double imgcrd[8], phi[4], theta[4];
        int stat[4];
        
        return (wcsp2s(wcs, 4, 2, pixcrd, imgcrd, phi, theta, corners, stat) == 0);
    }
};

#endif // FITSTILE_H
