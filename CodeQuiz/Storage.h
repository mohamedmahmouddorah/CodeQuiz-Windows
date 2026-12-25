#pragma once
#include "Models.h"
#include "Xlsx.h"
#include <windows.h>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cwctype>

// Data files (next to the .exe file):
//   students.dat : code|name
//   attempts.dat : code|name|subject|date|correct|total|seconds
//   CodeQuiz_Results.xlsx : the Excel file, rebuilt from the data every time something changes
namespace CodeQuiz
{
    class Storage
    {
    public:
        Storage() = delete;

        static std::wstring ExeDir()
        {
            wchar_t buf[MAX_PATH];
            GetModuleFileNameW(NULL, buf, MAX_PATH);
            std::wstring p = buf;
            size_t pos = p.find_last_of(L"\\/");
            return (pos == std::wstring::npos) ? L"." : p.substr(0, pos);
        }

        static std::wstring JoinPath(const std::wstring& a, const std::wstring& b)
        {
            if (a.empty()) return b;
            wchar_t last = a[a.size() - 1];
            if (last == L'\\' || last == L'/') return a + b;
            return a + L"\\" + b;
        }

        static std::wstring ExcelFile()
        {
            return JoinPath(ExeDir(), L"CodeQuiz_Results.xlsx");
        }

        // the Excel file of one subject (All = the full file)
        static std::wstring ExcelFile(const std::wstring& subject)
        {
            if (subject == L"All") return ExcelFile();
            std::wstring name = L"CodeQuiz_Results_" + subject + L".xlsx";
            return JoinPath(ExeDir(), name);
        }

        // Checks the code and registers a new student
        static bool Login(const std::wstring& code, const std::wstring& name)
        {
            try
            {
                std::vector<Student> students = ReadStudents();
                for (size_t i = 0; i < students.size(); i++)
                {
                    if (students[i].Code != code) continue;

                    if (!EqualsIgnoreCase(students[i].Name, name))
                    {
                        MessageBoxW(NULL, L"This code belongs to another student.", L"CodeQuiz",
                            MB_OK | MB_ICONWARNING);
                        return false;
                    }
                    ExportExcel();      // known student: just refresh the Excel file
                    return true;
                }

                Student added;
                added.Code = code;
                added.Name = name;
                students.push_back(added);
                WriteStudents(students);
                ExportExcel();
                return true;
            }
            catch (...)
            {
                ShowError(L"Could not read the data files.");
                return false;
            }
        }

        // the attempts of one student in one subject
        static std::vector<Attempt> LoadStudent(const std::wstring& code, const std::wstring& subject)
        {
            std::vector<Attempt> list;
            try
            {
                std::vector<Attempt> all = ReadAttempts();
                for (size_t i = 0; i < all.size(); i++)
                    if (all[i].Code == code && all[i].Subject == subject) list.push_back(all[i]);
            }
            catch (...)
            {
                ShowError(L"Could not read the results.");
            }
            return list;
        }

        // percentage of all the exams of one student
        static int TotalPercent(const std::wstring& code)
        {
            int correct = 0;
            int total = 0;
            try
            {
                std::vector<Attempt> all = ReadAttempts();
                for (size_t i = 0; i < all.size(); i++)
                {
                    if (all[i].Code != code) continue;
                    correct += all[i].Correct;
                    total += all[i].Total;
                }
            }
            catch (...)
            {
                ShowError(L"Could not read the results.");
            }
            return total == 0 ? 0 : (correct * 100) / total;
        }

        // the class report: one row per student, for "All" or one subject
        static std::vector<StudentRow> Report(const std::wstring& subject)
        {
            std::vector<StudentRow> rows;
            try
            {
                std::vector<Attempt> attempts = ReadAttempts();
                std::vector<Student> students = ReadStudents();
                for (size_t i = 0; i < students.size(); i++)
                {
                    StudentRow row;
                    row.Code = students[i].Code;
                    row.Name = students[i].Name;
                    for (size_t j = 0; j < attempts.size(); j++)
                    {
                        if (attempts[j].Code != students[i].Code) continue;
                        if (subject != L"All" && attempts[j].Subject != subject) continue;
                        row.Exams++;
                        row.Correct += attempts[j].Correct;
                        row.Total += attempts[j].Total;
                    }
                    rows.push_back(row);
                }
            }
            catch (...)
            {
                ShowError(L"Could not read the data files.");
            }
            return rows;
        }

        static void SaveResult(const Attempt& a)
        {
            try
            {
                std::wstring line = a.Code + L"|" + a.Name + L"|" + a.Subject + L"|" + a.Date + L"|"
                    + ToW(a.Correct) + L"|" + ToW(a.Total) + L"|" + ToW(a.Seconds);
                AppendLine(AttemptsFile(), line);
                ExportExcel();
            }
            catch (...)
            {
                ShowError(L"Could not save the result.");
            }
        }

        static void DeleteHistory(const std::wstring& code, const std::wstring& subject)
        {
            try
            {
                std::vector<Attempt> all = ReadAttempts();
                std::wstring text;
                for (size_t i = 0; i < all.size(); i++)
                {
                    if (all[i].Code == code && all[i].Subject == subject) continue;
                    text += AttemptLine(all[i]) + L"\r\n";
                }
                WriteAllText(AttemptsFile(), text);
                ExportExcel();
            }
            catch (...)
            {
                ShowError(L"Could not delete the history.");
            }
        }

        // Permanently removes a student and every attempt associated with the account.
        static bool DeleteAccount(const std::wstring& code)
        {
            try
            {
                std::vector<Student> students = ReadStudents();
                bool found = false;
                std::vector<Student> remainingStudents;

                for (size_t i = 0; i < students.size(); i++)
                {
                    if (students[i].Code == code) found = true;
                    else remainingStudents.push_back(students[i]);
                }

                if (!found) return false;

                std::vector<Attempt> attempts = ReadAttempts();
                std::wstring text;
                for (size_t i = 0; i < attempts.size(); i++)
                {
                    if (attempts[i].Code == code) continue;
                    text += AttemptLine(attempts[i]) + L"\r\n";
                }

                // Update both data files before rebuilding the Excel report.
                WriteStudents(remainingStudents);
                WriteAllText(AttemptsFile(), text);
                ExportExcel();
                return true;
            }
            catch (...)
            {
                ShowError(L"Could not delete the account.");
                return false;
            }
        }

        // Rebuilds the full Excel file (every subject).
        static bool ExportExcel()
        {
            return ExportExcel(L"All");
        }

        // Writes the Excel file of one subject: only the attempts of that subject
        // and only the students who took it. "All" writes the full file.
        // If Excel has the file open we ask the user to close it.
        static bool ExportExcel(const std::wstring& subject)
        {
            std::wstring target = ExcelFile(subject);
            std::wstring temp = target + L".tmp";
            while (true)
            {
                try
                {
                    std::vector<Student> students = ReadStudents();
                    std::vector<Attempt> attempts = ReadAttempts();

                    if (subject != L"All")
                    {
                        std::vector<Attempt> kept;
                        for (size_t i = 0; i < attempts.size(); i++)
                            if (attempts[i].Subject == subject) kept.push_back(attempts[i]);
                        attempts = kept;

                        std::vector<Student> taken;
                        for (size_t i = 0; i < students.size(); i++)
                        {
                            bool found = false;
                            for (size_t j = 0; j < attempts.size(); j++)
                                if (attempts[j].Code == students[i].Code) { found = true; break; }
                            if (found) taken.push_back(students[i]);
                        }
                        students = taken;
                    }

                    XlsxWriter::Save(temp, students, attempts, subject);
                    if (!CopyFileW(temp.c_str(), target.c_str(), FALSE))
                        throw std::runtime_error("copy");
                    DeleteFileW(temp.c_str());
                    return true;
                }
                catch (...)
                {
                    DeleteFileW(temp.c_str());
                    int r = MessageBoxW(NULL,
                        L"The Excel file is open. Close it, then press Retry.\r\n(The result is already saved in the program.)",
                        L"CodeQuiz", MB_RETRYCANCEL | MB_ICONWARNING);
                    if (r != IDRETRY) return false;
                }
            }
        }

        static std::wstring NowString()
        {
            SYSTEMTIME st;
            GetLocalTime(&st);
            wchar_t buf[32];
            swprintf(buf, 32, L"%02d/%02d/%04d %02d:%02d", st.wDay, st.wMonth, st.wYear, st.wHour, st.wMinute);
            return buf;
        }

        static std::wstring ToW(int v)
        {
            wchar_t buf[32];
            swprintf(buf, 32, L"%d", v);
            return buf;
        }

    private:
        static std::wstring StudentsFile()
        {
            return JoinPath(ExeDir(), L"students.dat");
        }

        static std::wstring AttemptsFile()
        {
            return JoinPath(ExeDir(), L"attempts.dat");
        }

        static std::wstring AttemptLine(const Attempt& a)
        {
            return a.Code + L"|" + a.Name + L"|" + a.Subject + L"|" + a.Date + L"|"
                + ToW(a.Correct) + L"|" + ToW(a.Total) + L"|" + ToW(a.Seconds);
        }

        static bool EqualsIgnoreCase(const std::wstring& a, const std::wstring& b)
        {
            if (a.size() != b.size()) return false;
            for (size_t i = 0; i < a.size(); i++)
                if (towlower(a[i]) != towlower(b[i])) return false;
            return true;
        }

        static std::string WideToUtf8(const std::wstring& w)
        {
            if (w.empty()) return std::string();
            int len = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), NULL, 0, NULL, NULL);
            std::string s(len, '\0');
            WideCharToMultiByte(CP_UTF8, 0, w.c_str(), (int)w.size(), &s[0], len, NULL, NULL);
            return s;
        }

        static std::wstring Utf8ToWide(const std::string& s)
        {
            if (s.empty()) return std::wstring();
            int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), NULL, 0);
            std::wstring w(len, L'\0');
            MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &w[0], len);
            return w;
        }

        static std::vector<std::wstring> ReadLines(const std::wstring& path)
        {
            std::vector<std::wstring> lines;
            std::ifstream f(WideToUtf8(path).c_str(), std::ios::binary);
            if (!f.is_open()) return lines;
            std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
            f.close();
            // strip UTF-8 BOM if present
            if (content.size() >= 3 && (unsigned char)content[0] == 0xEF && (unsigned char)content[1] == 0xBB && (unsigned char)content[2] == 0xBF)
                content = content.substr(3);
            std::string line;
            for (size_t i = 0; i <= content.size(); i++)
            {
                char c = (i < content.size()) ? content[i] : '\n';
                if (c == '\r') continue;
                if (c == '\n')
                {
                    std::wstring w = Utf8ToWide(line);
                    // trim
                    size_t a = 0; while (a < w.size() && iswspace(w[a])) a++;
                    size_t b = w.size(); while (b > a && iswspace(w[b-1])) b--;
                    std::wstring t = w.substr(a, b - a);
                    if (!t.empty()) lines.push_back(t);
                    line.clear();
                }
                else line += c;
            }
            return lines;
        }

        static void WriteAllText(const std::wstring& path, const std::wstring& text)
        {
            std::ofstream f(WideToUtf8(path).c_str(), std::ios::binary | std::ios::trunc);
            if (!f.is_open()) throw std::runtime_error("open");
            std::string s = WideToUtf8(text);
            f.write(s.data(), (std::streamsize)s.size());
        }

        static void AppendLine(const std::wstring& path, const std::wstring& line)
        {
            std::ofstream f(WideToUtf8(path).c_str(), std::ios::binary | std::ios::app);
            if (!f.is_open()) throw std::runtime_error("open");
            std::string s = WideToUtf8(line + L"\r\n");
            f.write(s.data(), (std::streamsize)s.size());
        }

        static std::vector<Student> ReadStudents()
        {
            std::vector<Student> list;
            std::vector<std::wstring> lines = ReadLines(StudentsFile());
            for (size_t i = 0; i < lines.size(); i++)
            {
                std::vector<std::wstring> p = Split(lines[i], L'|');
                if (p.size() != 2) continue;       // skip damaged lines

                Student s;
                s.Code = p[0];
                s.Name = p[1];
                list.push_back(s);
            }
            return list;
        }

        static void WriteStudents(const std::vector<Student>& students)
        {
            std::wstring text;
            for (size_t i = 0; i < students.size(); i++)
                text += students[i].Code + L"|" + students[i].Name + L"\r\n";
            WriteAllText(StudentsFile(), text);
        }

        static std::vector<Attempt> ReadAttempts()
        {
            std::vector<Attempt> list;
            std::vector<std::wstring> lines = ReadLines(AttemptsFile());
            for (size_t i = 0; i < lines.size(); i++)
            {
                std::vector<std::wstring> p = Split(lines[i], L'|');
                if (p.size() != 7) continue;       // skip damaged lines

                int correct = 0, total = 0, seconds = 0;
                if (!TryParseInt(p[4], correct)) continue;
                if (!TryParseInt(p[5], total)) continue;
                if (!TryParseInt(p[6], seconds)) continue;

                Attempt a;
                a.Code = p[0];
                a.Name = p[1];
                a.Subject = p[2];
                a.Date = p[3];
                a.Correct = correct;
                a.Total = total;
                a.Seconds = seconds;
                list.push_back(a);
            }
            return list;
        }

        static std::vector<std::wstring> Split(const std::wstring& s, wchar_t delim)
        {
            std::vector<std::wstring> parts;
            std::wstring cur;
            for (size_t i = 0; i < s.size(); i++)
            {
                if (s[i] == delim) { parts.push_back(cur); cur.clear(); }
                else cur += s[i];
            }
            parts.push_back(cur);
            return parts;
        }

        static bool TryParseInt(const std::wstring& s, int& out)
        {
            if (s.empty()) return false;
            wchar_t* end = NULL;
            long v = wcstol(s.c_str(), &end, 10);
            if (end == s.c_str() || *end != L'\0') return false;
            out = (int)v;
            return true;
        }

        static void ShowError(const std::wstring& message)
        {
            MessageBoxW(NULL, message.c_str(), L"CodeQuiz", MB_OK | MB_ICONERROR);
        }
    };
}
