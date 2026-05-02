QT       += core gui widgets

CONFIG   += c++17

TARGET    = LinearRegressionApp
TEMPLATE  = app

SOURCES += main.cpp \
           main_window.cpp \
           plot_widget.cpp \
           regression.cpp \
           csv_io.cpp

HEADERS += main_window.h \
           plot_widget.h \
           regression.h \
           csv_io.h

# UTF-8 для MSVC под Windows.
win32-msvc*: QMAKE_CXXFLAGS += /utf-8
