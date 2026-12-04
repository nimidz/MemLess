#ifndef TASK_SCHED_H
#define TASK_SCHED_H

#include <windows.h>
#include <stdio.h>

static BOOL TaskSched_RunHidden(LPCWSTR cmdLine)
{
    STARTUPINFOW si;
    PROCESS_INFORMATION pi;
    DWORD exitCode = 1;
    WCHAR buf[MAX_PATH + 256];

    lstrcpynW(buf, cmdLine, MAX_PATH + 256);
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    ZeroMemory(&pi, sizeof(pi));

    if (!CreateProcessW(NULL, buf, NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi))
        return FALSE;

    WaitForSingleObject(pi.hProcess, 6000);
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hProcess);
    CloseHandle(pi.hThread);
    return (exitCode == 0);
}

static BOOL TaskSched_CreateOnLogon(LPCWSTR exePath)
{
    WCHAR tempDir[MAX_PATH] = {0}, xmlPath[MAX_PATH] = {0}, cmd[MAX_PATH + 128];
    WCHAR escapedExe[MAX_PATH * 2] = {0};
    WCHAR xml[2048];
    HANDLE hFile;
    DWORD i, j = 0, wr = 0;
    BOOL ok;

    if (!exePath || !exePath[0]) return FALSE;

    for (i = 0; exePath[i] && j + 6 < MAX_PATH * 2; i++)
    {
        if (exePath[i] == L'&')      { lstrcpynW(&escapedExe[j], L"&amp;", 6); j += 5; }
        else if (exePath[i] == L'<') { lstrcpynW(&escapedExe[j], L"&lt;", 5); j += 4; }
        else if (exePath[i] == L'>') { lstrcpynW(&escapedExe[j], L"&gt;", 5); j += 4; }
        else                         { escapedExe[j++] = exePath[i]; }
    }
    escapedExe[j] = L'\0';

    GetTempPathW(MAX_PATH, tempDir);
    _snwprintf_s(xmlPath, MAX_PATH, _TRUNCATE, L"%sml_autostart.xml", tempDir);

    _snwprintf_s(xml, 2048, _TRUNCATE,
        L"\xFEFF<?xml version=\"1.0\" encoding=\"UTF-16\"?>\r\n"
        L"<Task version=\"1.2\" xmlns=\"http://schemas.microsoft.com/windows/2004/02/mit/task\">\r\n"
        L"  <Triggers>\r\n"
        L"    <LogonTrigger>\r\n"
        L"      <Enabled>true</Enabled>\r\n"
        L"      <Delay>PT3S</Delay>\r\n"
        L"    </LogonTrigger>\r\n"
        L"  </Triggers>\r\n"
        L"  <Principals>\r\n"
        L"    <Principal id=\"Author\">\r\n"
        L"      <LogonType>InteractiveToken</LogonType>\r\n"
        L"      <RunLevel>HighestAvailable</RunLevel>\r\n"
        L"    </Principal>\r\n"
        L"  </Principals>\r\n"
        L"  <Settings>\r\n"
        L"    <MultipleInstancesPolicy>IgnoreNew</MultipleInstancesPolicy>\r\n"
        L"    <DisallowStartIfOnBatteries>false</DisallowStartIfOnBatteries>\r\n"
        L"    <StopIfGoingOnBatteries>false</StopIfGoingOnBatteries>\r\n"
        L"    <AllowHardTerminate>false</AllowHardTerminate>\r\n"
        L"    <StartWhenAvailable>true</StartWhenAvailable>\r\n"
        L"    <RunOnlyIfNetworkAvailable>false</RunOnlyIfNetworkAvailable>\r\n"
        L"    <AllowStartOnDemand>true</AllowStartOnDemand>\r\n"
        L"    <Enabled>true</Enabled>\r\n"
        L"    <Hidden>false</Hidden>\r\n"
        L"    <ExecutionTimeLimit>PT0S</ExecutionTimeLimit>\r\n"
        L"  </Settings>\r\n"
        L"  <Actions Context=\"Author\">\r\n"
        L"    <Exec>\r\n"
        L"      <Command>\"%s\"</Command>\r\n"
        L"    </Exec>\r\n"
        L"  </Actions>\r\n"
        L"</Task>\r\n",
        escapedExe);

    hFile = CreateFileW(xmlPath, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return FALSE;
    WriteFile(hFile, xml, (DWORD)(lstrlenW(xml) * sizeof(WCHAR)), &wr, NULL);
    CloseHandle(hFile);

    _snwprintf_s(cmd, MAX_PATH + 128, _TRUNCATE, L"schtasks.exe /Create /TN \"MemLess\" /XML \"%s\" /F", xmlPath);
    ok = TaskSched_RunHidden(cmd);
    DeleteFileW(xmlPath);
    return ok;
}

static void TaskSched_Delete(void)
{
    TaskSched_RunHidden(L"schtasks.exe /Delete /TN \"MemLess\" /F");
    TaskSched_RunHidden(L"schtasks.exe /Delete /TN \"MemLessAdmin\" /F");
}

#endif /* TASK_SCHED_H */

