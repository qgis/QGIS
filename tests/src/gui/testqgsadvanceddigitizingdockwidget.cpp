/***************************************************************************
    testqgsadvanceddigitizingdockwidget.cpp
     --------------------------------------
    Date                 : February 2022
    Copyright            : (C) 2022 Alessandro Pasotti
    Email                : elpaso at itopen dot it
 ***************************************************************************
 *                                                                         *
 *   This program is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU General Public License as published by  *
 *   the Free Software Foundation; either version 2 of the License, or     *
 *   (at your option) any later version.                                   *
 *                                                                         *
 ***************************************************************************/
#include "qgsadvanceddigitizingdockwidget.h"
#include "qgsapplication.h"
#include "qgsbearingnumericformat.h"
#include "qgsmapcanvas.h"
#include "qgsnumericformat.h"
#include "qgssettingsregistrycore.h"
#include "qgstest.h"

#include <QCoreApplication>
#include <QLocale>
#include <QSignalSpy>
#include <QString>
#include <QTest>

using namespace Qt::StringLiterals;

class TestQgsAdvancedDigitizingDockWidget : public QObject
{
    Q_OBJECT
  public:
    TestQgsAdvancedDigitizingDockWidget() = default;

  private slots:
    void initTestCase();    // will be called before the first testfunction is executed.
    void cleanupTestCase(); // will be called after the last testfunction was executed.
    void init();            // will be called before each testfunction is executed.
    void cleanup();         // will be called after every testfunction.

    void parseUserInput();
    void angleAzimuthVisibility();
    void displayConstraintAngleValue();
    void displayConstraintAngleValueInGon();
};

void TestQgsAdvancedDigitizingDockWidget::initTestCase()
{
  QgsApplication::init();
  QgsApplication::initQgis();
  QgsApplication::showSettings();
}

void TestQgsAdvancedDigitizingDockWidget::cleanupTestCase()
{
  QgsApplication::exitQgis();
}

void TestQgsAdvancedDigitizingDockWidget::init()
{}

void TestQgsAdvancedDigitizingDockWidget::cleanup()
{}

void TestQgsAdvancedDigitizingDockWidget::parseUserInput()
{
  QgsProject::instance()->clear();
  QgsMapCanvas canvas;
  QgsAdvancedDigitizingDockWidget widget { &canvas };

  bool ok;
  double result;

  QLocale::setDefault( QLocale::English );

  result = widget.parseUserInput( u"1.2345"_s, Qgis::CadConstraintType::Generic, ok );
  QCOMPARE( result, 1.2345 );
  QVERIFY( ok );

  result = widget.parseUserInput( u"1,234.5"_s, Qgis::CadConstraintType::Generic, ok );
  QCOMPARE( result, 1234.5 );
  QVERIFY( ok );

  result = widget.parseUserInput( u"1,200.6/2"_s, Qgis::CadConstraintType::Generic, ok );
  QCOMPARE( result, 600.3 );
  QVERIFY( ok );

  result = widget.parseUserInput( u"1200.6/2"_s, Qgis::CadConstraintType::Generic, ok );
  QCOMPARE( result, 600.3 );
  QVERIFY( ok );

  // Italian locale (comma as decimal separator)
  QLocale::setDefault( QLocale::Italian );

  result = widget.parseUserInput( u"1,2345"_s, Qgis::CadConstraintType::Generic, ok );
  QCOMPARE( result, 1.2345 );
  QVERIFY( ok );

  result = widget.parseUserInput( u"1.234,5"_s, Qgis::CadConstraintType::Generic, ok );
  QCOMPARE( result, 1234.5 );
  QVERIFY( ok );

  result = widget.parseUserInput( u"1.200,6/2"_s, Qgis::CadConstraintType::Generic, ok );
  QCOMPARE( result, 600.3 );
  QVERIFY( ok );

  result = widget.parseUserInput( u"1200,6/2"_s, Qgis::CadConstraintType::Generic, ok );
  QCOMPARE( result, 600.3 );
  QVERIFY( ok );

  // Test UOMs for angles and distance
  QLocale::setDefault( QLocale::English );
  result = widget.parseUserInput( u"120.123"_s, Qgis::CadConstraintType::Angle, ok );
  QCOMPARE( result, 120.123 );
  QVERIFY( ok );

  result = widget.parseUserInput( u"120.123°"_s, Qgis::CadConstraintType::Angle, ok );
  QCOMPARE( result, 120.123 );
  QVERIFY( ok );

  result = widget.parseUserInput( u"120.123 °"_s, Qgis::CadConstraintType::Angle, ok );
  QCOMPARE( result, 120.123 );
  QVERIFY( ok );

  QgsProject::instance()->setDistanceUnits( Qgis::DistanceUnit::NauticalMiles );

  result = widget.parseUserInput( u"120.123"_s, Qgis::CadConstraintType::Distance, ok );
  QCOMPARE( result, 120.123 );
  QVERIFY( ok );

  result = widget.parseUserInput( u"120.123 NM"_s, Qgis::CadConstraintType::Distance, ok );
  QCOMPARE( result, 120.123 );
  QVERIFY( ok );

  result = widget.parseUserInput( u"120.123NM"_s, Qgis::CadConstraintType::Distance, ok );
  QCOMPARE( result, 120.123 );
  QVERIFY( ok );

  // Set a CRS using feet as units
  QgsProject::instance()->setDistanceUnits( Qgis::DistanceUnit::Meters );
  widget.mMapCanvas->mapSettings().setDestinationCrs( QgsCoordinateReferenceSystem( u"EPSG:3739"_s ) );
  result = widget.parseUserInput( u"100"_s, Qgis::CadConstraintType::Distance, ok );
  QCOMPARE( result, 100.0 * QgsUnitTypes::fromUnitToUnitFactor( Qgis::DistanceUnit::Meters, Qgis::DistanceUnit::FeetUSSurvey ) );
  QVERIFY( ok );

  // Change angle unit in QGIS settings and verify that we parse user input in those units
  // but convert the value so that it is ready to be saved in standardized units (degrees)
  QgsSettingsRegistryCore::settingsMeasureAngleUnits->setValue( QgsUnitTypes::encodeUnit( Qgis::AngleUnit::Gon ) );

  result = widget.parseUserInput( u"200"_s, Qgis::CadConstraintType::Angle, ok );
  QCOMPARE( result, 180 ); // Degrees
  QVERIFY( ok );

  result = widget.parseUserInput( u"200 gon"_s, Qgis::CadConstraintType::Angle, ok );
  QCOMPARE( result, 180 ); // Degrees
  QVERIFY( ok );

  result = widget.parseUserInput( u"200gon"_s, Qgis::CadConstraintType::Angle, ok );
  QCOMPARE( result, 180 ); // Degrees
  QVERIFY( ok );

  // Restore default angle unit
  QgsSettingsRegistryCore::settingsMeasureAngleUnits->setValue( QgsUnitTypes::encodeUnit( Qgis::AngleUnit::Degrees ) );
}

void TestQgsAdvancedDigitizingDockWidget::angleAzimuthVisibility()
{
  // Checks that azimuth is visibible even if the angle constraint is locked
  // See: issue GH #61587
  QgsProject::instance()->clear();
  QgsMapCanvas canvas;
  canvas.mapSettings().setDestinationCrs( QgsCoordinateReferenceSystem( u"EPSG:3857"_s ) );
  QgsAdvancedDigitizingDockWidget widget { &canvas };
  widget.setCadEnabled( true );
  widget.setPoints( { QgsPointXY( 0, 0 ), QgsPointXY( 1, 0 ) } );
  widget.mAngleConstraint->setLockMode( QgsAdvancedDigitizingDockWidget::CadConstraint::HardLock );
  widget.mAngleConstraint->setValue( 45 );
  QCOMPARE( widget.mAngleConstraint->lockMode(), QgsAdvancedDigitizingDockWidget::CadConstraint::HardLock );

  QSignalSpy spy( &widget, &QgsAdvancedDigitizingDockWidget::valueBearingChanged );

  // Add one point at 45 degrees angle
  const QgsPoint point( 2, 1 );
  widget.addPoint( point );
  widget.updateUnlockedConstraintValues( point );

  QCOMPARE( spy.count(), 1 );
  QList<QVariant> args = spy.takeFirst();
  const QgsNumericFormatContext context;
  const QString bearingText { QgsProject::instance()->displaySettings()->bearingFormat()->formatDouble( 45, context ) };
  QCOMPARE( args.at( 0 ).toString(), bearingText );
}

void TestQgsAdvancedDigitizingDockWidget::displayConstraintAngleValue()
{
  QgsProject::instance()->clear();
  QgsMapCanvas canvas;
  QgsAdvancedDigitizingDockWidget widget { &canvas };

  QLocale::setDefault( QLocale::English );

  const QgsAdvancedDigitizingDockWidget::CadConstraint *angleConstraint = widget.constraintAngle();
  const int precision = angleConstraint->precision();

  widget.setAngle( u"12"_s, QgsAdvancedDigitizingDockWidget::WidgetSetMode::ReturnPressed );
  QCOMPARE( angleConstraint->displayValue(), QgsUnitTypes::formatAngle( 12, precision, Qgis::AngleUnit::Degrees ) );

  widget.setAngle( u"289.34"_s, QgsAdvancedDigitizingDockWidget::WidgetSetMode::ReturnPressed );
  QCOMPARE( angleConstraint->displayValue(), QgsUnitTypes::formatAngle( 289.34, precision, Qgis::AngleUnit::Degrees ) );
}

void TestQgsAdvancedDigitizingDockWidget::displayConstraintAngleValueInGon()
{
  // Choose a non-default angle unit
  QgsSettingsRegistryCore::settingsMeasureAngleUnits->setValue( QgsUnitTypes::encodeUnit( Qgis::AngleUnit::Gon ) );

  QgsProject::instance()->clear();
  QgsMapCanvas canvas;
  QgsAdvancedDigitizingDockWidget widget { &canvas };

  QLocale::setDefault( QLocale::English );

  QgsAdvancedDigitizingDockWidget::CadConstraint *angleConstraint = widget.mAngleConstraint.get();
  angleConstraint->setLockMode( QgsAdvancedDigitizingDockWidget::CadConstraint::LockMode::SoftLock );
  const int precision = angleConstraint->precision();

  // Save '12 gon' (the user input) as the angle constraint
  widget.updateConstraintValue( angleConstraint, u"12 gon"_s, true );

  // The stored value is standardized and saved in degrees
  QCOMPARE( angleConstraint->value(), QgsUnitTypes::fromUnitToUnitFactor( Qgis::AngleUnit::Gon, Qgis::AngleUnit::Degrees ) * 12 );

  // The display value is in the current angle unit chosen in settings
  QCOMPARE( angleConstraint->displayValue(), QgsUnitTypes::formatAngle( 12, precision, Qgis::AngleUnit::Gon ) );

  // Repeat checks with another value
  widget.updateConstraintValue( angleConstraint, u"289.34 gon"_s, true );
  const double currentConstraintInDegrees = QgsUnitTypes::fromUnitToUnitFactor( Qgis::AngleUnit::Gon, Qgis::AngleUnit::Degrees ) * 289.34;
  QCOMPARE( angleConstraint->value(), currentConstraintInDegrees );
  QCOMPARE( angleConstraint->displayValue(), QgsUnitTypes::formatAngle( 289.34, precision, Qgis::AngleUnit::Gon ) );

  // Restore default angle unit
  QgsSettingsRegistryCore::settingsMeasureAngleUnits->setValue( QgsUnitTypes::encodeUnit( Qgis::AngleUnit::Degrees ) );

  // Check that the current stored value remains, and the display value is adjusted accordingly
  QCOMPARE( angleConstraint->value(), currentConstraintInDegrees );
  QCOMPARE( angleConstraint->displayValue(), QgsUnitTypes::formatAngle( currentConstraintInDegrees, precision, Qgis::AngleUnit::Degrees ) );

  // Set a constraint angle in degrees (current unit now)
  widget.updateConstraintValue( angleConstraint, u"37°"_s, true );

  // Check that the display value corresponds to that value and those units
  QCOMPARE( angleConstraint->displayValue(), QgsUnitTypes::formatAngle( 37, precision, Qgis::AngleUnit::Degrees ) );
}

QGSTEST_MAIN( TestQgsAdvancedDigitizingDockWidget )
#include "testqgsadvanceddigitizingdockwidget.moc"
