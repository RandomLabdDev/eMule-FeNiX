// eMule Fenix - GPL-2.0-or-later. See license.txt.
#include "stdafx.h"
#include "FenixModLookup.h"
#include "FenixModData.h"
#include "FenixCommunityHashList.h"
#include "Preferences.h"
#include "OtherFunctions.h"

#include <condition_variable>
#include <fstream>
#include <memory>
#include <mutex>
#include <thread>

namespace {
struct FileStamp {
    bool exists = false;
    uint64 size = 0;
    FILETIME modified{};
    bool operator==(const FileStamp& other) const {
        return exists == other.exists && size == other.size
            && CompareFileTime(&modified, &other.modified) == 0;
    }
};

FileStamp GetStamp(const CString& path)
{
    WIN32_FILE_ATTRIBUTE_DATA data;
    FileStamp result;
    if (GetFileAttributesEx(path, GetFileExInfoStandard, &data)
        && (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
        result.exists = true;
        result.size = (static_cast<uint64>(data.nFileSizeHigh) << 32) | data.nFileSizeLow;
        result.modified = data.ftLastWriteTime;
    }
    return result;
}

CString FromDatabaseText(const std::string& text)
{
    if (text.empty())
        return CString();
    const int length = static_cast<int>(text.size());
    UINT codePage = CP_UTF8;
    int chars = MultiByteToWideChar(codePage, MB_ERR_INVALID_CHARS, text.data(), length, nullptr, 0);
    if (chars == 0) {
        codePage = CP_ACP; // Legacy MorphXT lists may use the system ANSI code page.
        chars = MultiByteToWideChar(codePage, 0, text.data(), length, nullptr, 0);
    }
    CString result;
    if (chars > 0) {
        MultiByteToWideChar(codePage, 0, text.data(), length, result.GetBuffer(chars), chars);
        result.ReleaseBuffer(chars);
    }
    return result;
}

bool Succeeded(const FenixModData::LoadResult& result) { return result.success; }
bool Succeeded(bool result) { return result; }

// One optional data file. Parsing never happens on the calling (GUI) thread:
// a worker builds a new database and swaps it in when it is complete.
template<class Database>
class DatabaseSlot {
public:
    typedef std::shared_ptr<const Database> Snapshot;

    // wait: block until a load in progress has finished, for answers which must
    // not be missed. Otherwise the previous (or empty) data is returned meanwhile.
    Snapshot Get(const CString& path, uint64 maxBytes, bool wait, HWND repaint = NULL, bool force = false) {
        std::unique_lock<std::mutex> lock(m_mutex);
        if (repaint != NULL)
            m_repaint = repaint;
        const DWORD now = GetTickCount();
        const bool pathChanged = path != m_path;
        if (!m_loading && (force || pathChanged || !m_initialized || now - m_checked >= 5000)) {
            m_checked = now;
            m_initialized = true;
            if (pathChanged) {
                m_path = path;
                m_data = std::make_shared<const Database>();
            }
            const FileStamp current = GetStamp(path);
            if (force || pathChanged || !(current == m_stamp)) {
                // Remember this attempt too: a malformed unchanged file must not be
                // parsed repeatedly; edit it or force a reload to retry.
                m_stamp = current;
                if (!current.exists)
                    m_data = std::make_shared<const Database>();
                else if (current.size <= maxBytes) // not an accidental backup or unbounded file
                    StartLoad(path);
            }
        }
        if (wait)
            m_done.wait(lock, [this] { return !m_loading; });
        return m_data;
    }

    void Clear() {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (!m_loading) {
            m_data = std::make_shared<const Database>();
            m_stamp = FileStamp{};
            m_initialized = false;
        }
    }

private:
    void StartLoad(const CString& path) {
        m_loading = true;
        try {
            // A deep copy: CString buffers are otherwise shared between threads.
            std::thread(&DatabaseSlot::Load, this, std::wstring(static_cast<LPCWSTR>(path))).detach();
        } catch (const std::exception&) {
            m_loading = false;
        }
    }

    void Load(std::wstring path) {
        std::shared_ptr<Database> loaded;
        try {
            std::ifstream input(path.c_str(), std::ios::binary);
            if (input.is_open()) {
                loaded = std::make_shared<Database>();
                if (!Succeeded(loaded->Load(input)))
                    loaded.reset(); // keep the active data on failure
            }
        } catch (const std::exception&) {
            loaded.reset();
        }
        HWND repaint;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if (loaded)
                m_data = loaded;
            m_loading = false;
            repaint = m_repaint;
        }
        m_done.notify_all();
        if (repaint != NULL && loaded)
            ::InvalidateRect(repaint, NULL, FALSE);
    }

    std::mutex m_mutex;
    std::condition_variable m_done;
    Snapshot m_data = std::make_shared<const Database>();
    CString m_path;
    FileStamp m_stamp;
    HWND m_repaint = NULL;
    DWORD m_checked = 0;
    bool m_initialized = false;
    bool m_loading = false;
};

struct Databases {
    DatabaseSlot<FenixModData::CountryDatabase> countries;
    DatabaseSlot<FenixModData::FakeDatabase> fakes;
    DatabaseSlot<FenixCommunityHashList> communityHashes;
};

// Never destroyed: a worker may still be running while the process exits.
Databases& Data() { static Databases* data = new Databases; return *data; }

const uint64 kMaxDatabaseBytes = 128ULL * 1024 * 1024;

CString DataPath(LPCTSTR name)
{
    CString folder = thePrefs.GetMuleDirectory(EMULE_CONFIGDIR, false);
    if (!folder.IsEmpty() && folder[folder.GetLength() - 1] != _T('\\'))
        folder += _T('\\');
    return folder + name;
}
}

CString Fenix_GetCountryName(uint32 networkIP, HWND hRepaint)
{
    const auto countries = Data().countries.Get(DataPath(_T("ip-to-country.csv")), kMaxDatabaseBytes, false, hRepaint);
    const auto* country = countries->FindNetworkIP(networkIP);
    return country == nullptr ? CString() : FromDatabaseText(country->name);
}

CString Fenix_GetFakeTitle(const uchar* hash, uint64 size)
{
    const auto fakes = Data().fakes.Get(DataPath(_T("fakes.dat")), kMaxDatabaseBytes, true);
    const auto* fake = fakes->Find(hash, size);
    return fake == nullptr ? CString() : FromDatabaseText(fake->title);
}

void Fenix_PreloadModDatabases()
{
    Data().fakes.Get(DataPath(_T("fakes.dat")), kMaxDatabaseBytes, false);
}

void Fenix_ReloadModDatabases()
{
    Data().countries.Get(DataPath(_T("ip-to-country.csv")), kMaxDatabaseBytes, false, NULL, true);
    Data().fakes.Get(DataPath(_T("fakes.dat")), kMaxDatabaseBytes, false, NULL, true);
    if (thePrefs.GetFenixXtremeUploadEnabled())
        Data().communityHashes.Get(DataPath(_T("fincan.met")), FenixCommunityHashList::MaxBytes, false, NULL, true);
}

CString Fenix_GetCommunityHashInfo(const uchar* hash)
{
    // Installing a local list and enabling Xtreme are both required. No query
    // reaches the list when off, and no network download is ever performed.
    if (hash == nullptr)
        return CString();
    if (!thePrefs.GetFenixXtremeUploadEnabled()) {
        Data().communityHashes.Clear();
        return CString();
    }
    const auto hashes = Data().communityHashes.Get(DataPath(_T("fincan.met")), FenixCommunityHashList::MaxBytes, true);
    return hashes->Contains(hash)
        ? CString(_T("Hash en la lista Fincan local (informativo, no verificado: el userhash puede suplantarse)")) : CString();
}
