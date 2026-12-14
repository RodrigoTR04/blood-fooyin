/*
 * Fooyin
 * Copyright © 2026, Luke Taylor <luket@pm.me>
 *
 * Fooyin is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Fooyin is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Fooyin.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include <utils/settings/settingsmanager.h>

#include <gtest/gtest.h>

#include <QFile>
#include <QSettings>
#include <QTemporaryDir>

using namespace Qt::StringLiterals;

namespace Fooyin::Testing {
class SettingsExportTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        ASSERT_TRUE(m_dir.isValid());
    }

    [[nodiscard]] QString path(const QString& name) const
    {
        return m_dir.filePath(name);
    }

    QTemporaryDir m_dir;
};

TEST_F(SettingsExportTest, ExportIncludesDefaultsAndFileOnlyKeys)
{
    {
        QSettings file{path(u"source.conf"_s), QSettings::IniFormat};
        file.setValue(u"DirBrowser/ShowIcons"_s, false);
    }

    SettingsManager settings{path(u"source.conf"_s)};
    settings.createSetting(u"Interface/Changed"_s, 1);
    settings.createSetting(u"Interface/Default"_s, u"default"_s);
    settings.createTempSetting(u"Temporary"_s, 5);
    settings.set(u"Interface/Changed"_s, 2);

    ASSERT_TRUE(settings.exportSettings(path(u"export.ini"_s)));

    const QSettings exported{path(u"export.ini"_s), QSettings::IniFormat};
    EXPECT_EQ(exported.value(u"Interface/Changed"_s).toInt(), 2);
    EXPECT_EQ(exported.value(u"Interface/Default"_s).toString(), u"default"_s);
    EXPECT_EQ(exported.value(u"DirBrowser/ShowIcons"_s).toBool(), false);
    EXPECT_FALSE(exported.contains(u"Temporary"_s));

    // Exporting doesn't save anything to the settings file itself
    const QSettings source{path(u"source.conf"_s), QSettings::IniFormat};
    EXPECT_FALSE(source.contains(u"Interface/Changed"_s));
}

TEST_F(SettingsExportTest, ExportReplacesExistingFile)
{
    {
        QSettings old{path(u"export.ini"_s), QSettings::IniFormat};
        old.setValue(u"Stale"_s, true);
    }

    const SettingsManager settings{path(u"source.conf"_s)};
    ASSERT_TRUE(settings.exportSettings(path(u"export.ini"_s)));

    const QSettings exported{path(u"export.ini"_s), QSettings::IniFormat};
    EXPECT_FALSE(exported.contains(u"Stale"_s));
}

TEST_F(SettingsExportTest, ExportFailsForUnwritablePath)
{
    // Exporting to a directory can't succeed
    const SettingsManager settings{path(u"source.conf"_s)};
    EXPECT_FALSE(settings.exportSettings(m_dir.path()));
}

TEST_F(SettingsExportTest, ImportRejectsOtherFiles)
{
    SettingsManager settings{path(u"target.conf"_s)};

    EXPECT_FALSE(settings.queueImport(path(u"missing.ini"_s)));

    {
        QSettings other{path(u"other.ini"_s), QSettings::IniFormat};
        other.setValue(u"Interface/Changed"_s, 3);
    }
    EXPECT_FALSE(settings.queueImport(path(u"other.ini"_s)));

    QFile json{path(u"other.json"_s)};
    ASSERT_TRUE(json.open(QIODevice::WriteOnly));
    json.write(R"({"Interface": {"Changed": 3}})");
    json.close();
    EXPECT_FALSE(settings.queueImport(path(u"other.json"_s)));
}

TEST_F(SettingsExportTest, ImportedSettingsLoadOnNextStart)
{
    {
        SettingsManager source{path(u"source.conf"_s)};
        source.createSetting(u"Interface/Changed"_s, 1);
        source.createSetting(u"Interface/Default"_s, u"default"_s);
        source.set(u"Interface/Changed"_s, 2);
        source.fileSet(u"DirBrowser/ShowIcons"_s, false);
        ASSERT_TRUE(source.exportSettings(path(u"export.ini"_s)));
    }

    {
        SettingsManager target{path(u"target.conf"_s)};
        target.createSetting(u"Interface/Changed"_s, 1);
        target.createSetting(u"Interface/Default"_s, u"default"_s);
        target.set(u"Interface/Default"_s, u"custom"_s);
        target.fileSet(u"Library/Unrelated"_s, 7);

        ASSERT_TRUE(target.queueImport(path(u"export.ini"_s)));
        // Nothing changes until the import is applied at shutdown
        EXPECT_EQ(target.value(u"Interface/Changed"_s).toInt(), 1);

        target.storeSettings();
        target.applyPendingImport();
    }

    SettingsManager restarted{path(u"target.conf"_s)};
    restarted.createSetting(u"Interface/Changed"_s, 1);
    restarted.createSetting(u"Interface/Default"_s, u"default"_s);

    EXPECT_EQ(restarted.value(u"Interface/Changed"_s).toInt(), 2);
    EXPECT_EQ(restarted.value(u"Interface/Default"_s).toString(), u"default"_s);
    // Imported defaults are removed from the file rather than written
    EXPECT_TRUE(restarted.fileContains(u"Interface/Changed"_s));
    EXPECT_FALSE(restarted.fileContains(u"Interface/Default"_s));
    EXPECT_EQ(restarted.fileValue(u"DirBrowser/ShowIcons"_s).toBool(), false);
    EXPECT_EQ(restarted.fileValue(u"Library/Unrelated"_s).toInt(), 7);
    EXPECT_FALSE(restarted.fileContains(u"SettingsExport/Version"_s));
}

TEST_F(SettingsExportTest, ClearedImportIsNotApplied)
{
    {
        SettingsManager source{path(u"source.conf"_s)};
        source.createSetting(u"Interface/Changed"_s, 1);
        source.set(u"Interface/Changed"_s, 2);
        ASSERT_TRUE(source.exportSettings(path(u"export.ini"_s)));
    }

    SettingsManager target{path(u"target.conf"_s)};
    ASSERT_TRUE(target.queueImport(path(u"export.ini"_s)));
    target.clearPendingImport();
    target.applyPendingImport();

    EXPECT_FALSE(target.fileContains(u"Interface/Changed"_s));
}
} // namespace Fooyin::Testing
