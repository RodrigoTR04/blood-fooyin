/*
 * Fooyin
 * Copyright © 2025, Luke Taylor <luket@pm.me>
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

#include <utils/stringcollator.h>

#include <unicode/ucol.h>
#include <unicode/uvernum.h>

#include <QLocale>
#include <QLoggingCategory>

#include <mutex>
#include <string>
#include <unordered_map>

Q_LOGGING_CATEGORY(COLLATOR, "fy.collator")

using namespace Qt::StringLiterals;

namespace {
UCollator* cloneBaseCollator(const QByteArray& localeName, UErrorCode* status)
{
    static std::mutex cacheMutex;
    static std::unordered_map<std::string, UCollator*> baseCollators;

    const std::string key{localeName.constData(), static_cast<size_t>(localeName.size())};

    const std::scoped_lock lock{cacheMutex};
    auto it = baseCollators.find(key);
    if(it == baseCollators.end()) {
        UCollator* base = ucol_open(key.c_str(), status);
        if(U_FAILURE(*status) || !base) {
            return nullptr;
        }
        it = baseCollators.emplace(key, base).first;
    }

#if U_ICU_VERSION_MAJOR_NUM >= 71
    return ucol_clone(it->second, status);
#else
    return ucol_safeClone(it->second, nullptr, nullptr, status);
#endif
}
} // namespace

namespace Fooyin {
class StringCollatorPrivate
{
public:
    void init()
    {
        cleanup();

        if(m_locale.language() == QLocale::C) {
            m_dirty = false;
            return;
        }

        UErrorCode status     = U_ZERO_ERROR;
        const QByteArray name = m_locale.bcp47Name().replace('-'_L1, '_'_L1).toLatin1();

        m_collator = cloneBaseCollator(name, &status);

        if(U_FAILURE(status)) {
            qCWarning(COLLATOR) << "Could not create collator: " << status;
            m_dirty = false;
            return;
        }

        ucol_setAttribute(m_collator, UCOL_NORMALIZATION_MODE, UCOL_ON, &status);

        status = U_ZERO_ERROR;
        ucol_setAttribute(m_collator, UCOL_STRENGTH,
                          (m_caseSensitivity == Qt::CaseSensitive) ? UCOL_DEFAULT_STRENGTH : UCOL_SECONDARY, &status);
        if(U_FAILURE(status)) {
            qCWarning(COLLATOR) << "Failed to set case sensitivity of collator: " << status;
        }

        status = U_ZERO_ERROR;
        ucol_setAttribute(m_collator, UCOL_NUMERIC_COLLATION, m_numericMode ? UCOL_ON : UCOL_OFF, &status);
        if(U_FAILURE(status)) {
            qCWarning(COLLATOR) << "Failed to set numeric collation of collator: " << status;
        }

        status = U_ZERO_ERROR;
        ucol_setAttribute(m_collator, UCOL_ALTERNATE_HANDLING, UCOL_NON_IGNORABLE, &status);
        if(U_FAILURE(status)) {
            qCWarning(COLLATOR) << "Failed to set numeric collation of collator: " << status;
        }

        m_dirty = false;
    }

    void cleanup()
    {
        if(m_collator) {
            ucol_close(m_collator);
        }
        m_collator = nullptr;
    }

    QLocale m_locale;
    Qt::CaseSensitivity m_caseSensitivity{Qt::CaseSensitive};
    bool m_numericMode{true};
    bool m_dirty{true};

    UCollator* m_collator{nullptr};
};

StringCollator::StringCollator()
    : p{std::make_unique<StringCollatorPrivate>()}
{
    p->init();
}

StringCollator::~StringCollator()
{
    p->cleanup();
}

Qt::CaseSensitivity StringCollator::caseSensitivity() const
{
    return p->m_caseSensitivity;
}

void StringCollator::setCaseSensitivity(Qt::CaseSensitivity sensitivity)
{
    if(std::exchange(p->m_caseSensitivity, sensitivity) != sensitivity) {
        p->m_dirty = true;
    }
}

bool StringCollator::numericMode() const
{
    return p->m_numericMode;
}

void StringCollator::setNumericMode(bool enabled)
{
    if(std::exchange(p->m_numericMode, enabled) != enabled) {
        p->m_dirty = true;
    }
}

int StringCollator::compare(QStringView s1, QStringView s2) const
{
    if(s1.isEmpty()) {
        return s2.isEmpty() ? 0 : -1;
    }

    if(s2.isEmpty()) {
        return 1;
    }

    if(s1 == s2) {
        return 0;
    }

    if(p->m_dirty) {
        p->init();
    }

    if(!p->m_collator) {
        // Fallback: simple string comparison
        return s1.compare(s2, p->m_caseSensitivity);
    }

    return ucol_strcoll(p->m_collator, reinterpret_cast<const UChar*>(s1.data()), s1.size(),
                        reinterpret_cast<const UChar*>(s2.data()), s2.size());
}

QByteArray StringCollator::sortKey(QStringView s) const
{
    std::string key;
    sortKey(s, key);
    return QByteArray{key.data(), static_cast<qsizetype>(key.size())};
}

void StringCollator::sortKey(QStringView s, std::string& out) const
{
    if(s.isEmpty()) {
        out.clear();
        return;
    }

    if(p->m_dirty) {
        p->init();
    }

    if(!p->m_collator) {
        out.resize(static_cast<size_t>(s.size()) * 2);
        const bool foldCase = p->m_caseSensitivity == Qt::CaseInsensitive;
        for(qsizetype i = 0; i < s.size(); ++i) {
            const QChar ch       = foldCase ? s.at(i).toCaseFolded() : s.at(i);
            const uint16_t code  = ch.unicode();
            out[static_cast<size_t>(i) * 2]     = static_cast<char>(code >> 8);
            out[static_cast<size_t>(i) * 2 + 1] = static_cast<char>(code & 0xFF);
        }
        return;
    }

    uint8_t stackBuf[256];
    const auto* src    = reinterpret_cast<const UChar*>(s.data());
    const auto srcLen  = static_cast<int32_t>(s.size());
    const int32_t len  = ucol_getSortKey(p->m_collator, src, srcLen, stackBuf, static_cast<int32_t>(sizeof(stackBuf)));

    if(len <= 0) {
        out.clear();
        return;
    }

    if(len <= static_cast<int32_t>(sizeof(stackBuf))) {
        out.assign(reinterpret_cast<const char*>(stackBuf), static_cast<size_t>(len - 1));
        return;
    }

    out.resize(static_cast<size_t>(len));
    ucol_getSortKey(p->m_collator, src, srcLen, reinterpret_cast<uint8_t*>(out.data()), len);
    out.resize(static_cast<size_t>(len - 1));
}

StringSortProxyModel::StringSortProxyModel(QObject* parent)
    : QSortFilterProxyModel{parent}
{ }

bool StringSortProxyModel::lessThan(const QModelIndex& left, const QModelIndex& right) const
{
    const auto leftValue  = left.data(sortRole());
    const auto rightValue = right.data(sortRole());

    if(leftValue.typeId() != QMetaType::QString || rightValue.typeId() != QMetaType::QString) {
        return QSortFilterProxyModel::lessThan(left, right);
    }

    m_collator.setCaseSensitivity(sortCaseSensitivity());
    return m_collator.compare(leftValue.toString(), rightValue.toString()) < 0;
}
} // namespace Fooyin
