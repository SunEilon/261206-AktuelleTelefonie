#define WIN32 1
#include <iostream>
#include <string>
#include <regex>
#include <windows.h>
#include <shellapi.h>
#include <tapi3.h>
#pragma comment(lib, "Shell32.lib")
using namespace std;

string standardisiereNummer(string nummer)
{
    // (0) entfernen
    nummer = regex_replace(
        nummer,
        regex(R"(\(\s*0\s*\))"),
        "");

    // Erst alles auﬂer Ziffern und + entfernen
    nummer = regex_replace(
        nummer,
        regex(R"([^0-9+])"),
        "");

    // Alle + auﬂer dem ersten + entfernen
    if (!nummer.empty() && nummer[0] == '+')
    {
        nummer = "+" +
            regex_replace(nummer.substr(1), regex(R"(\+)"), "");
    }
    else
    {
        nummer = regex_replace(nummer, regex(R"(\+)"), "");
    }
	// Alle + durch 00 ersetzen
    nummer = std::regex_replace(nummer, std::regex(R"(\+)"), "00");
    return nummer;
}

void PrintErrorMessage(HRESULT hr)
{
    LPVOID errorMsg = nullptr;

    FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER |
        FORMAT_MESSAGE_FROM_SYSTEM |
        FORMAT_MESSAGE_IGNORE_INSERTS,
        NULL,
        hr,
        MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPWSTR)&errorMsg,
        0,
        NULL);

    wcerr << L"HRESULT: 0x"
        << hex
        << hr
        << dec
        << endl;

    if (errorMsg)
    {
        wcerr << (LPCWSTR)errorMsg << endl;
        LocalFree(errorMsg);
    }
}
bool istKostenpflichtig(const string& nummer)
{
    if (nummer.rfind("0900", 0) == 0) return true;
    if (nummer.rfind("0137", 0) == 0) return true;
    if (nummer.rfind("0180", 0) == 0) return true;

    if (nummer.rfind("004900", 0) == 0) return true;
    if (nummer.rfind("0049137", 0) == 0) return true;
    if (nummer.rfind("0049180", 0) == 0) return true;

    return false;
}
bool istAuslandsvorwahl(const string& nummer)
{
    return nummer.starts_with("00") &&
        !nummer.starts_with("0049");
}

bool istMobilfunk(const string& nummer)
{
    if (nummer.rfind("015", 0) == 0) return true;
    if (nummer.rfind("016", 0) == 0) return true;
    if (nummer.rfind("017", 0) == 0) return true;

    if (nummer.rfind("004915", 0) == 0) return true;
    if (nummer.rfind("004916", 0) == 0) return true;
    if (nummer.rfind("004917", 0) == 0) return true;

    return false;
}
bool istUngueltig(const string& nummer)
{
    return nummer.length() >= 5 &&
        nummer[0] == '0' &&
        nummer[1] == '0' &&
        nummer[4] == '0';
}
void callPhoneNumber(const string& phoneNumber)
{
    string telUri = "tel:" + phoneNumber;

    HINSTANCE result = ShellExecuteA(
        nullptr,
        "open",
        telUri.c_str(),
        nullptr,
        nullptr,
        SW_SHOWNORMAL);

    if ((INT_PTR)result > 32)
    {
        cout << "Telefonlink erfolgreich geoeffnet." << endl;
    }
    else
    {
        cerr << "Fehler beim Oeffnen des Telefonlinks." << endl;
    }
}

HRESULT callPhoneNumberFestnetz(const string& phoneNumberStr)
{
    HRESULT hr = S_OK;

    wstring phoneNumber(
        phoneNumberStr.begin(),
        phoneNumberStr.end());

    hr = CoInitializeEx(
        nullptr,
        COINIT_APARTMENTTHREADED);

    if (FAILED(hr))
    {
        PrintErrorMessage(hr);
        return hr;
    }

    ITTAPI* pTapi = nullptr;

    hr = CoCreateInstance(
        CLSID_TAPI,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_ITTAPI,
        (void**)&pTapi);

    if (FAILED(hr))
    {
        PrintErrorMessage(hr);
        CoUninitialize();
        return hr;
    }

    hr = pTapi->Initialize();

    if (FAILED(hr))
    {
        PrintErrorMessage(hr);
        pTapi->Release();
        CoUninitialize();
        return hr;
    }

    ITAddress* pAddress = nullptr;
    IEnumAddress* pEnumAddress = nullptr;

    hr = pTapi->EnumerateAddresses(&pEnumAddress);

    if (FAILED(hr))
    {
        PrintErrorMessage(hr);

        pTapi->Shutdown();
        pTapi->Release();
        CoUninitialize();

        return hr;
    }

    ULONG fetched = 0;

    hr = pEnumAddress->Next(
        1,
        &pAddress,
        &fetched);

    if (FAILED(hr) || fetched == 0)
    {
        cerr << "Keine TAPI-Adresse gefunden."
            << endl;

        pEnumAddress->Release();

        pTapi->Shutdown();
        pTapi->Release();
        CoUninitialize();

        return E_FAIL;
    }

    ITBasicCallControl* pCallControl = nullptr;

    BSTR bstrPhoneNumber =
        SysAllocString(phoneNumber.c_str());

    hr = pAddress->CreateCall(
        bstrPhoneNumber,
        LINEADDRESSTYPE_PHONENUMBER,
        TAPIMEDIATYPE_AUDIO,
        &pCallControl);

    SysFreeString(bstrPhoneNumber);

    if (FAILED(hr))
    {
        PrintErrorMessage(hr);

        pAddress->Release();
        pEnumAddress->Release();

        pTapi->Shutdown();
        pTapi->Release();
        CoUninitialize();

        return hr;
    }

    hr = pCallControl->Connect(VARIANT_TRUE);

    if (FAILED(hr))
    {
        PrintErrorMessage(hr);
    }
    else
    {
        cout << "Anruf erfolgreich gestartet."
            << endl;
    }

    if (pCallControl)
        pCallControl->Release();

    if (pAddress)
        pAddress->Release();

    if (pEnumAddress)
        pEnumAddress->Release();

    pTapi->Shutdown();
    pTapi->Release();

    CoUninitialize();

    return hr;
}

int main(int argc, char* argv[])
{

    string eingabe;

    for (int i = 1; i < argc; i++)
    {
        eingabe += argv[i];
    }

    if (eingabe.length() > 200)
    {
        eingabe = eingabe.substr(0, 200);

        cerr
            << "Warnung: Eingabe auf 200 Zeichen gekuerzt."
            << endl;
    }


    string phoneNumber =
        standardisiereNummer(eingabe);

	if (phoneNumber.length() < 4 || istUngueltig(phoneNumber))
    {
        cerr
            << "Keine gueltige Telefonnummer erkannt."
            << endl;
        return 1;
    }

    cout
        << "Standardisierte Nummer: "
        << phoneNumber
        << endl;

    HRESULT hr = S_OK;

    if (istKostenpflichtig(phoneNumber))
    {
        char antwort;

        cout << "Warnung: kostenpflichtige Rufnummer erkannt: "
            << phoneNumber << endl;

        cout << "Anruf trotzdem ausfuehren? (y/n): ";

        cin >> antwort;

        if (!(antwort == 'y' || antwort == 'Y'))
        {
            cout << "Anruf abgebrochen." << endl;
            return 0;
        }
    }

    if (istAuslandsvorwahl(phoneNumber))
    {
        cout
            << "Warnung: Auslandsvorwahl erkannt: "
            << phoneNumber << endl;
        callPhoneNumber(phoneNumber);
		return 0;
    }

    if (istMobilfunk(phoneNumber))
    {
        cout
            << "Mobilfunknummer erkannt."
            << endl;
        callPhoneNumber(phoneNumber);
    }
    else
    {
        cout
            << "Festnetznummer erkannt."
            << endl;
        hr = callPhoneNumberFestnetz(phoneNumber);
    }

    return FAILED(hr);
}