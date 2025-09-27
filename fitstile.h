#ifndef FITSTILE_H
#define FITSTILE_H

#include <QString>

extern "C" {
    #include <wcs.h>
    #include <wcshdr.h>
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
    struct wcsprm *wcs; // WCS structure for proper coordinate transformation
    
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
};

#endif // FITSTILE_H
