///////////////////////////////////////////////////////////////////////////////////
// Copyright (C) 2026 Donald Chitester                                            //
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

#include <cmath>
#include "util/simpleserializer.h"
#include "audioscopesettings.h"

AudioScopeSettings::AudioScopeSettings()
{
    resetToDefaults();
}

void AudioScopeSettings::resetToDefaults()
{
    m_mode = 0;
    m_zoom = 1.0;
    m_persistenceMs = 500;
    m_segmentMs = 21;
    m_granularity = 1;
    m_smooth = false;
    m_palette = 0;
    m_glow = true;
}

QByteArray AudioScopeSettings::serialize() const
{
    SimpleSerializer s(2);
    s.writeS32(1, m_mode);
    s.writeDouble(2, m_zoom);
    s.writeS32(3, m_persistenceMs);
    s.writeS32(4, m_segmentMs);
    s.writeS32(5, m_granularity);
    s.writeBool(6, m_smooth);
    s.writeS32(7, m_palette);
    s.writeBool(8, m_glow);
    return s.final();
}

bool AudioScopeSettings::deserialize(const QByteArray& data)
{
    SimpleDeserializer d(data);

    if (!d.isValid()) {
        resetToDefaults();
        return false;
    }

    if (d.getVersion() == 1)
    {
        d.readS32(1, &m_mode, 0);
        if (m_mode < 0 || m_mode > 1) m_mode = 0;
        d.readDouble(2, &m_zoom, 1.0);
        if (m_zoom < 0.25) m_zoom = 0.25;
        if (m_zoom > 8.0) m_zoom = 8.0;
        int decay = 50;
        d.readS32(3, &decay, 50);
        if (decay < 2 || decay > 98) decay = 50;
        m_persistenceMs = qBound(50, (int) std::lround(1000.0 / (double) decay), 5000);
        d.readS32(4, &m_segmentMs, 21);
        if (m_segmentMs < 3 || m_segmentMs > 85) m_segmentMs = 21;
        d.readS32(5, &m_granularity, 1);
        if (m_granularity < 1 || m_granularity > 32) m_granularity = 1;
        d.readBool(6, &m_smooth, false);
        m_palette = 0;
        m_glow = true;
        return true;
    }

    if (d.getVersion() == 2)
    {
        d.readS32(1, &m_mode, 0);
        if (m_mode < 0 || m_mode > 1) m_mode = 0;
        d.readDouble(2, &m_zoom, 1.0);
        if (m_zoom < 0.25) m_zoom = 0.25;
        if (m_zoom > 8.0) m_zoom = 8.0;
        d.readS32(3, &m_persistenceMs, 500);
        m_persistenceMs = qBound(50, m_persistenceMs, 5000);
        d.readS32(4, &m_segmentMs, 21);
        if (m_segmentMs < 3 || m_segmentMs > 85) m_segmentMs = 21;
        d.readS32(5, &m_granularity, 1);
        if (m_granularity < 1 || m_granularity > 32) m_granularity = 1;
        d.readBool(6, &m_smooth, false);
        d.readS32(7, &m_palette, 0);
        m_palette = qBound(0, m_palette, 3);
        d.readBool(8, &m_glow, true);
        return true;
    }

    resetToDefaults();
    return false;
}

void AudioScopeSettings::formatTo(SWGSDRangel::SWGObject *swgObject) const
{
    // Audio Scope settings are persisted as a workspace/feature-settings blob. There is no
    // dedicated WebAPI object yet; keep the Serializable contract for the GLScopeGUI-style
    // widget/buddy pattern.
    (void) swgObject;
}

void AudioScopeSettings::updateFrom(const QStringList& keys, const SWGSDRangel::SWGObject *swgObject)
{
    (void) keys;
    (void) swgObject;
}
