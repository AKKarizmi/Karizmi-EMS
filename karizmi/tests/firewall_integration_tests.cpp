// SPDX-License-Identifier: GPL-3.0-or-later
// Include the implementation to exercise the private COM helper directly;
// there is deliberately no privileged test entry point in the shipped app.
#include "../src/firewall.cpp"
#include <iostream>

using namespace karizmi;
void require(bool ok, const char* text) { if (!ok) throw std::runtime_error(text); }

size_t countRules(INetFwRules* rules, const std::wstring& name) {
    Com<IUnknown> unknown; check(rules->get__NewEnum(unknown.address()));
    Com<IEnumVARIANT> iterator;
    check(unknown->QueryInterface(IID_IEnumVARIANT, reinterpret_cast<void**>(iterator.address())));
    size_t count = 0;
    for (;;) {
        VARIANT value; VariantInit(&value); ULONG fetched = 0;
        const auto next = iterator->Next(1, &value, &fetched);
        if (next == S_FALSE) { VariantClear(&value); break; }
        check(next);
        Com<INetFwRule> rule;
        const auto result = value.pdispVal->QueryInterface(__uuidof(INetFwRule), reinterpret_cast<void**>(rule.address()));
        VariantClear(&value); check(result);
        BSTR actual = nullptr; check(rule->get_Name(&actual));
        if (actual && name == actual) ++count;
        SysFreeString(actual);
    }
    return count;
}

int main() {
    const auto initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(initialized)) return 1;
    int result = 0;
    try {
        Network network;
        DWORD session = 0; require(ProcessIdToSessionId(GetCurrentProcessId(), &session), "session lookup");
        const auto prefix = identity(executable(), session);
        Com<INetFwPolicy2> policy;
        check(CoCreateInstance(__uuidof(NetFwPolicy2), nullptr, CLSCTX_INPROC_SERVER, __uuidof(INetFwPolicy2), reinterpret_cast<void**>(policy.address())));
        Com<INetFwRules> rules; check(policy->get_Rules(rules.address()));
        for (const auto* suffix : {L"Discovery", L"Bootstrap", L"Stream"})
            require(countRules(rules.p, prefix + L"." + suffix) == 0, "test namespace already in use; refusing to alter it");
        {
            Firewall firewall(Role::Student, session);
            FirewallRequest request; request.mode = AccessMode::Recovery;
            auto apply = [&] {
                auto response = firewall.apply(request);
                if (response.error) {
                    std::wcerr << L"Firewall error 0x" << std::hex << response.error << L": " << response.message << L'\n';
                    throw std::runtime_error("firewall request failed (administrator access and an eligible IPv4 adapter required)");
                }
            };
            apply();
            for (int i = 0; i < 20; ++i) apply();
            require(countRules(rules.p, prefix + L".Discovery") == 1, "discovery accumulated");
            require(countRules(rules.p, prefix + L".Bootstrap") == 1, "bootstrap accumulated");

            // Reproduce old-build duplicates with disabled, executable-scoped
            // objects. A subsequent refresh must consolidate them.
            for (int i = 0; i < 3; ++i) {
                Com<INetFwRule> duplicate;
                check(CoCreateInstance(__uuidof(NetFwRule), nullptr, CLSCTX_INPROC_SERVER, __uuidof(INetFwRule), reinterpret_cast<void**>(duplicate.address())));
                check(duplicate->put_Name(Bstr(prefix + L".Discovery")));
                check(duplicate->put_Grouping(Bstr(L"Karizmi Exam temporary access")));
                check(duplicate->put_ApplicationName(Bstr(executable())));
                check(duplicate->put_Enabled(VARIANT_FALSE));
                check(rules->Add(duplicate.p));
            }
            require(countRules(rules.p, prefix + L".Discovery") == 4, "duplicate fixture missing");
            apply();
            require(countRules(rules.p, prefix + L".Discovery") == 1, "old duplicates not consolidated");
            request.bootstrap += 10;
            require(firewall.apply(request).error==ERROR_INVALID_PARAMETER,"unbound bootstrap port accepted");
            request.bootstrap=BootstrapPort; apply();
            require(countRules(rules.p, prefix + L".Bootstrap") == 1, "scope update accumulated");
            Com<INetFwRule> bootstrap; check(rules->Item(Bstr(prefix + L".Bootstrap"), bootstrap.address()));
            BSTR port = nullptr; check(bootstrap->get_LocalPorts(&port));
            const bool correctPort = port && std::to_wstring(request.bootstrap) == port; SysFreeString(port);
            require(correctPort, "invalid port request changed a rule");

            request.mode = AccessMode::Session; strcpy_s(request.peer, "192.0.2.1"); apply();
            require(countRules(rules.p, prefix + L".Discovery") == 0 && countRules(rules.p, prefix + L".Bootstrap") == 0, "recovery access not removed");
            require(countRules(rules.p, prefix + L".Stream") == 1, "session rule missing");
            request.mode = AccessMode::Recovery; apply();
            require(countRules(rules.p, prefix + L".Stream") == 0, "stream rule not removed on recovery");
            request.mode = AccessMode::Remove; apply();
            request.mode = AccessMode::Remove; apply();
            request.mode = AccessMode::Recovery; apply(); // destructor cleanup
        }
        for (const auto* suffix : {L"Discovery", L"Bootstrap", L"Stream"})
            require(countRules(rules.p, prefix + L"." + suffix) == 0, "cleanup left rules");
        std::cout << "Firewall refresh, duplicate repair, scope update, session/recovery transition and cleanup passed\n";
    } catch (const Failure& failure) {
        std::cerr << "Firewall HRESULT: " << std::hex << failure.code << '\n'; result = 1;
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; result = 1; }
    CoUninitialize(); return result;
}
