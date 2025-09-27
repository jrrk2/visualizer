# Generate Xcode project
default:
	qmake -spec macx-xcode fits_visualizer.pro
	for i in moc_mainwindow.cpp; do /opt/homebrew/Cellar/qt/6.9.2/share/qt/libexec/moc `echo $$i|sed -e 's=^moc_==' -e 's=.cpp=.h='` -o $$i; done
