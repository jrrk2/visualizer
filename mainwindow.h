#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QVector>
#include <QString>
#include <QComboBox>

struct FitsTile;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

private slots:
    void onSelectDirectory();
    void onScanDirectory();
    void onExportImage();
    void visualizeTilesWithThumbnails();
    void onFilterChanged(const QString &filter);

private:
    QGraphicsScene *scene;
    QGraphicsView *view;
    QVector<FitsTile> tiles;
    QString currentDirectory;
    QComboBox *filterCombo;
    QString selectedFilter;

    void scanDirectoryRecursive(const QString &path);
    bool readFitsWCS(const QString &filepath, FitsTile &tile);
    bool readFitsImage(const QString &filepath, QImage &thumbnail, int maxSize = 200);
    void visualizeTiles();
    void calculateBounds(double &minRA, double &maxRA, double &minDec, double &maxDec);
    QString createFilterDisplayName(const QString &filterCode);
};

#endif // MAINWINDOW_H
