///////////////////////////////////////////////////////////////////////////////////
// Copyright (C) 2020 Jon Beniston, M7RCE                                        //
//                                                                               //
// This program is free software; you can redistribute it and/or modify          //
// it under the terms of the GNU General Public License as published by          //
// the Free Software Foundation as version 3 of the License, or                  //
// (at your option) any later version.                                           //
//                                                                               //
// This program is distributed in the hope that it will be useful,               //
// but WITHOUT ANY WARRANTY; without even the implied warranty of                //
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the                  //
// GNU General Public License V3 for more details.                               //
//                                                                               //
// You should have received a copy of the GNU General Public License             //
// along with this program. If not, see <http://www.gnu.org/licenses/>.          //
///////////////////////////////////////////////////////////////////////////////////

#include <QLineEdit>
#include <QMessageBox>

#include "adsbdemodfeeddialog.h"
#include "adsbdemodsettings.h"

static bool parseCoordinate(const QString& text, double minValue, double maxValue, double& value)
{
    const QString trimmed = text.trimmed();

    if (trimmed.isEmpty()) {
        return false;
    }

    bool ok = false;
    const double parsed = trimmed.toDouble(&ok);

    if (!ok || parsed < minValue || parsed > maxValue) {
        return false;
    }

    value = parsed;
    return true;
}

ADSBDemodFeedDialog::ADSBDemodFeedDialog(ADSBDemodSettings *settings, QWidget* parent) :
    QDialog(parent),
    m_settings(settings),
    ui(new Ui::ADSBDemodFeedDialog)
{
    ui->setupUi(this);
    ui->exportClientEnabled->setChecked(m_settings->m_exportClientEnabled);
    ui->exportClientHost->lineEdit()->setText(m_settings->m_exportClientHost);
    ui->exportClientPort->setValue(m_settings->m_exportClientPort);
    ui->exportClientFormat->setCurrentIndex((int)m_settings->m_exportClientFormat);
    ui->exportServerEnabled->setChecked(m_settings->m_exportServerEnabled);
    ui->exportServerPort->setValue(m_settings->m_exportServerPort);
    ui->importEnabled->setChecked(m_settings->m_importEnabled);
    ui->importHost->setCurrentIndex(ui->importHost->findText(m_settings->m_importHost));
    ui->importClientId->setText(m_settings->m_importClientId);
    ui->importClientSecret->setText(m_settings->m_importClientSecret);
    ui->importParameters->setText(m_settings->m_importParameters);
    ui->importPeriod->setValue(m_settings->m_importPeriod);
    ui->latitudeMin->setText(m_settings->m_importMinLatitude);
    ui->latitudeMax->setText(m_settings->m_importMaxLatitude);
    ui->longitudeMin->setText(m_settings->m_importMinLongitude);
    ui->longitudeMax->setText(m_settings->m_importMaxLongitude);
}

ADSBDemodFeedDialog::~ADSBDemodFeedDialog()
{
    delete ui;
}

void ADSBDemodFeedDialog::accept()
{
    if (ui->importEnabled->isChecked())
    {
        const QString clientId = ui->importClientId->text().trimmed();
        const QString clientSecret = ui->importClientSecret->text().trimmed();

        if (clientId.isEmpty() != clientSecret.isEmpty())
        {
            QMessageBox::warning(this, tr("Feed Settings"),
                tr("Authenticated OpenSky import needs both a Client ID and a Client Secret. "
                   "Leave both empty for anonymous import, or fill in both."));
            return;
        }

        double latMin = 0.0, latMax = 0.0, lonMin = 0.0, lonMax = 0.0;
        const bool boundsValid = parseCoordinate(ui->latitudeMin->text(), -90.0, 90.0, latMin)
            && parseCoordinate(ui->latitudeMax->text(), -90.0, 90.0, latMax)
            && parseCoordinate(ui->longitudeMin->text(), -180.0, 180.0, lonMin)
            && parseCoordinate(ui->longitudeMax->text(), -180.0, 180.0, lonMax);

        if (!boundsValid)
        {
            QMessageBox::warning(this, tr("Feed Settings"),
                tr("Latitude Min/Max (-90..90) and Longitude Min/Max (-180..180) are required "
                   "when Enable import is checked.\n\n"
                   "Without a geographic area OpenSky returns thousands of aircraft worldwide, "
                   "which can freeze SDRangel."));
            return;
        }

        if (latMin >= latMax || lonMin >= lonMax)
        {
            QMessageBox::warning(this, tr("Feed Settings"),
                tr("Latitude Min must be less than Latitude Max, and Longitude Min less than "
                   "Longitude Max."));
            return;
        }
    }

    m_settings->m_exportClientEnabled = ui->exportClientEnabled->isChecked();
    m_settings->m_exportClientHost = ui->exportClientHost->currentText();
    m_settings->m_exportClientPort = ui->exportClientPort->value();
    m_settings->m_exportClientFormat = (ADSBDemodSettings::FeedFormat )ui->exportClientFormat->currentIndex();
    m_settings->m_exportServerEnabled = ui->exportServerEnabled->isChecked();
    m_settings->m_exportServerPort = ui->exportServerPort->value();
    m_settings->m_importEnabled = ui->importEnabled->isChecked();
    m_settings->m_importHost = ui->importHost->currentText();
    m_settings->m_importClientId = ui->importClientId->text();
    m_settings->m_importClientSecret = ui->importClientSecret->text();
    m_settings->m_importParameters = ui->importParameters->text();
    m_settings->m_importPeriod = ui->importPeriod->value();
    m_settings->m_importMinLatitude = ui->latitudeMin->text();
    m_settings->m_importMaxLatitude = ui->latitudeMax->text();
    m_settings->m_importMinLongitude = ui->longitudeMin->text();
    m_settings->m_importMaxLongitude = ui->longitudeMax->text();

    QDialog::accept();
}

void ADSBDemodFeedDialog::on_exportClientHost_currentIndexChanged(int value)
{
    if (value == 0)
    {
        ui->exportClientHost->lineEdit()->setText("feed.adsbexchange.com");
        ui->exportClientPort->setValue(30005);
        ui->exportClientFormat->setCurrentIndex(0);
    }
    else if (value == 1)
    {
        ui->exportClientHost->lineEdit()->setText("data.adsbhub.org");
        ui->exportClientPort->setValue(5002);
        ui->exportClientFormat->setCurrentIndex(1);
    }
}
