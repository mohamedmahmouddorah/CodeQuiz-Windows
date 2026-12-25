#pragma once
#include "Models.h"
#include "XlsxParts.h"
#include <windows.h>
#include <string>
#include <vector>
//????? ?? ?????
#include <fstream>
//???? ?? ?????
#include <sstream>
#include <cstdio>
#include <cstdint>
#include <algorithm>
#include <map>

// Writes a real Excel file (.xlsx) without any extra library.
// An .xlsx file is a zip file that contains XML files.
// Sheets: Students (summary), Results (every attempt), By Subject (choose a subject).
namespace CodeQuiz
{
    class XlsxWriter
    {
    public:
        XlsxWriter() = delete;

        // subject: "All" for the full file, or the one subject the file is made for
        static void Save(const std::wstring& path, const std::vector<Student>& students,
            const std::vector<Attempt>& attempts, const std::wstring& subject)
        {
            std::string p = WideToUtf8(path);
            std::ofstream f(p.c_str(), std::ios::binary | std::ios::trunc);
            if (!f.is_open()) throw std::runtime_error("open xlsx");

            ZipBuilder zip(f);
            zip.Add("[Content_Types].xml", XlsxParts::ContentTypes());
            zip.Add("_rels/.rels", XlsxParts::RootRels());
            zip.Add("xl/workbook.xml", XlsxParts::Workbook());
            zip.Add("xl/_rels/workbook.xml.rels", XlsxParts::WorkbookRels());
            zip.Add("xl/styles.xml", XlsxParts::Styles());
            zip.Add("xl/worksheets/sheet1.xml", StudentsSheet(students, attempts));
            zip.Add("xl/worksheets/sheet2.xml", ResultsSheet(attempts));
            zip.Add("xl/worksheets/sheet3.xml", SubjectSheet(students, attempts, subject));
            zip.Finish();
        }

    private:
        // ---------- tiny ZIP (stored, no compression) ----------
        struct ZipEntry {
            std::string name;
            uint32_t crc;
            uint32_t size;
            uint32_t offset;
        };

        class ZipBuilder
        {
        public:
            ZipBuilder(std::ofstream& out) : out_(out), offset_(0) {}

            void Add(const std::string& name, const std::string& data)
            {
                ZipEntry e;
                e.name = name;
                e.crc = Crc32(data);
                e.size = (uint32_t)data.size();
                e.offset = offset_;

                // local file header
                Write32(0x04034b50);
                Write16(20);            // version needed
                Write16(0);             // flags
                Write16(0);             // method = stored
                Write16(0); Write16(0); // mod time/date
                Write32(e.crc);
                Write32(e.size);        // compressed size
                Write32(e.size);        // uncompressed size
                Write16((uint16_t)name.size());
                Write16(0);             // extra len
                WriteBytes(name.data(), name.size());
                WriteBytes(data.data(), data.size());

                offset_ += 30 + (uint32_t)name.size() + e.size;
                entries_.push_back(e);
            }

            void Finish()
            {
                uint32_t cdStart = offset_;
                for (size_t i = 0; i < entries_.size(); i++)
                {
                    const ZipEntry& e = entries_[i];
                    Write32(0x02014b50); // central dir header
                    Write16(20);         // version made by
                    Write16(20);         // version needed
                    Write16(0);          // flags
                    Write16(0);          // method
                    Write16(0); Write16(0);
                    Write32(e.crc);
                    Write32(e.size);
                    Write32(e.size);
                    Write16((uint16_t)e.name.size());
                    Write16(0); Write16(0); Write16(0); Write16(0);
                    Write32(0);          // external attrs
                    Write32(e.offset);
                    WriteBytes(e.name.data(), e.name.size());
                    offset_ += 46 + (uint32_t)e.name.size();
                }
                uint32_t cdSize = offset_ - cdStart;
                // end of central dir
                Write32(0x06054b50);
                Write16(0); Write16(0);
                Write16((uint16_t)entries_.size());
                Write16((uint16_t)entries_.size());
                Write32(cdSize);
                Write32(cdStart);
                Write16(0);
            }

        private:
            std::ofstream& out_;
            std::vector<ZipEntry> entries_;
            uint32_t offset_;

            void Write16(uint16_t v) { out_.put((char)(v & 0xFF)); out_.put((char)((v >> 8) & 0xFF)); }
            void Write32(uint32_t v) {
                out_.put((char)(v & 0xFF)); out_.put((char)((v >> 8) & 0xFF));
                out_.put((char)((v >> 16) & 0xFF)); out_.put((char)((v >> 24) & 0xFF));
            }
            void WriteBytes(const char* data, size_t len) { if (len) out_.write(data, (std::streamsize)len); }

            static uint32_t Crc32(const std::string& data)
            {
                uint32_t crc = 0xFFFFFFFFu;
                for (size_t i = 0; i < data.size(); i++)
                {
                    crc ^= (unsigned char)data[i];
                    for (int k = 0; k < 8; k++)
                        crc = (crc >> 1) ^ (0xEDB88320u & (-(int)(crc & 1)));
                }
                return crc ^ 0xFFFFFFFFu;
            }
        };

        // ---------- helpers ----------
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

        // style numbers (see the cellXfs list in XlsxParts::Styles)
        static const int sHeader = 1;
        static const int sText = 2;
        static const int sNumber = 4;
        static const int sPercent = 6;
        static const int sTime = 8;
        static const int sDate = 10;
        static const int sLabel = 12;
        static const int sDropdown = 13;
        static const int sHint = 14;

        static std::string Esc(const std::wstring& s)
        {
            std::string out;
            for (size_t i = 0; i < s.size(); i++)
            {
                wchar_t c = s[i];
                if (c == L'&') out += "&amp;";
                else if (c == L'<') out += "&lt;";
                else if (c == L'>') out += "&gt;";
                else if (c == L'"') out += "&quot;";
                else if (c == L'\'') out += "&apos;";
                else
                {
                    // encode as UTF-8
                    wchar_t buf[2] = { c, 0 };
                    out += WideToUtf8(std::wstring(buf, 1));
                }
            }
            return out;
        }

        static std::string Num(double v)
        {
            // round-trip style formatting similar to "R" invariant
            char buf[64];
            // if it's an integer value, print without decimal noise
            double iv = (double)(long long)v;
            if (v == iv && v < 1e15 && v > -1e15)
                sprintf(buf, "%.0f", v);
            else
                sprintf(buf, "%.15g", v);
            // ensure decimal point not locale-dependent (we use sprintf which is C locale by default)
            return std::string(buf);
        }

        static std::string IToS(int v)
        {
            char buf[32]; sprintf(buf, "%d", v); return std::string(buf);
        }

        static std::string Ref(const std::string& column, int row)
        {
            return column + IToS(row);
        }

        // every second row has a light background: style + 1
        static int Band(int style, int index)
        {
            return (index % 2 == 1) ? style + 1 : style;
        }

        static void TextCell(std::string& sb, const std::string& cell, int style, const std::wstring& text)
        {
            sb += "<c r=\""; sb += cell; sb += "\" s=\""; sb += IToS(style);
            sb += "\" t=\"inlineStr\"><is><t>"; sb += Esc(text); sb += "</t></is></c>";
        }

        static void NumberCell(std::string& sb, const std::string& cell, int style, double value)
        {
            sb += "<c r=\""; sb += cell; sb += "\" s=\""; sb += IToS(style);
            sb += "\"><v>"; sb += Num(value); sb += "</v></c>";
        }

        // a formula and its result (Excel calculates it again when the file is opened)
        static void FormulaCell(std::string& sb, const std::string& cell, int style, const std::string& formula, double value)
        {
            sb += "<c r=\""; sb += cell; sb += "\" s=\""; sb += IToS(style);
            sb += "\"><f>"; sb += XmlEsc(formula); sb += "</f><v>"; sb += Num(value); sb += "</v></c>";
        }

        static void FormulaTextCell(std::string& sb, const std::string& cell, int style, const std::string& formula, const std::string& value)
        {
            sb += "<c r=\""; sb += cell; sb += "\" s=\""; sb += IToS(style);
            sb += "\" t=\"str\"><f>"; sb += XmlEsc(formula); sb += "</f><v>"; sb += XmlEsc(value); sb += "</v></c>";
        }

        static std::string XmlEsc(const std::string& s)
        {
            std::string out;
            for (size_t i = 0; i < s.size(); i++)
            {
                char c = s[i];
                if (c == '&') out += "&amp;";
                else if (c == '<') out += "&lt;";
                else if (c == '>') out += "&gt;";
                else out += c;
            }
            return out;
        }

        static void StartRow(std::string& sb, int row, bool tall)
        {
            sb += "<row r=\""; sb += IToS(row);
            if (tall) sb += "\" ht=\"26\" customHeight=\"1";
            sb += "\">";
        }

        static void EndRow(std::string& sb)
        {
            sb += "</row>";
        }

        static void HeaderRow(std::string& sb, int row, const std::vector<std::wstring>& titles)
        {
            StartRow(sb, row, true);
            for (size_t i = 0; i < titles.size(); i++)
            {
                std::string col(1, (char)('A' + (int)i));
                TextCell(sb, Ref(col, row), sHeader, titles[i]);
            }
            EndRow(sb);
        }

        static std::string Fmt(const std::string& tmpl, const std::vector<std::string>& args)
        {
            // replaces {0}, {1}, ... in template
            std::string out = tmpl;
            for (size_t i = 0; i < args.size(); i++)
            {
                std::string key = "{" + IToS((int)i) + "}";
                size_t pos = 0;
                while ((pos = out.find(key, pos)) != std::string::npos)
                {
                    out.replace(pos, key.size(), args[i]);
                    pos += args[i].size();
                }
            }
            return out;
        }

        static std::string Head(const std::vector<int>& widths, int freezeRow)
        {
            std::string cols;
            for (size_t i = 0; i < widths.size(); i++)
            {
                std::vector<std::string> a; a.push_back(IToS((int)i + 1)); a.push_back(IToS(widths[i]));
                cols += Fmt(XlsxParts::ColT(), a);
            }
            std::vector<std::string> a; a.push_back(IToS(freezeRow)); a.push_back(IToS(freezeRow + 1)); a.push_back(cols);
            return Fmt(XlsxParts::HeadT(), a);
        }

        static std::string CondFormat(const std::string& range, const std::string& first)
        {
            std::vector<std::string> a; a.push_back(range); a.push_back(first);
            return Fmt(XlsxParts::CfT(), a);
        }

        // correct / total / exams of one student (subject "All" = every subject)
        static void Totals(const Student& s, const std::wstring& subject, const std::vector<Attempt>& attempts,
            int& exams, int& correct, int& total)
        {
            exams = 0; correct = 0; total = 0;
            for (size_t i = 0; i < attempts.size(); i++)
            {
                if (attempts[i].Code != s.Code) continue;
                if (subject != L"All" && attempts[i].Subject != subject) continue;
                exams++;
                correct += attempts[i].Correct;
                total += attempts[i].Total;
            }
        }

        static double ParseCodeNumber(const std::wstring& code)
        {
            // parse as number (same as Double::Parse in invariant culture)
            std::string s = WideToUtf8(code);
            return atof(s.c_str());
        }

        static bool ParseDateToOADate(const std::wstring& date, double& oa)
        {
            // expected "dd/MM/yyyy HH:mm"
            int d=0,m=0,y=0,hh=0,mm=0;
            if (swscanf(date.c_str(), L"%d/%d/%d %d:%d", &d, &m, &y, &hh, &mm) != 5) return false;
            // compute OLE Automation date (days since 1899-12-30)
            SYSTEMTIME st; ZeroMemory(&st, sizeof(st));
            st.wDay = (WORD)d; st.wMonth = (WORD)m; st.wYear = (WORD)y;
            st.wHour = (WORD)hh; st.wMinute = (WORD)mm; st.wSecond = 0;
            // convert via FILETIME
            FILETIME ft;
            if (!SystemTimeToFileTime(&st, &ft)) return false;
            ULARGE_INTEGER uli; uli.LowPart = ft.dwLowDateTime; uli.HighPart = ft.dwHighDateTime;
            // FILETIME is 100-ns since 1601-01-01. OADate 0 is 1899-12-30.
            // difference in days: (filetime - oa_epoch_filetime) / 864000000000
            // oa epoch 1899-12-30 as FILETIME:
            SYSTEMTIME oaEpoch; ZeroMemory(&oaEpoch, sizeof(oaEpoch));
            oaEpoch.wYear = 1899; oaEpoch.wMonth = 12; oaEpoch.wDay = 30;
            FILETIME ftEpoch;
            if (!SystemTimeToFileTime(&oaEpoch, &ftEpoch)) return false;
            ULARGE_INTEGER uEpoch; uEpoch.LowPart = ftEpoch.dwLowDateTime; uEpoch.HighPart = ftEpoch.dwHighDateTime;
            double days = ((double)((long long)uli.QuadPart - (long long)uEpoch.QuadPart)) / 864000000000.0;
            oa = days;
            return true;
        }

        // ---------- sheet 1 : Students (code, name, percentage) ----------
        static std::string StudentsSheet(const std::vector<Student>& students, const std::vector<Attempt>& attempts)
        {
            std::vector<int> widths; widths.push_back(14); widths.push_back(32); widths.push_back(14);
            std::string sb = Head(widths, 1);
            std::vector<std::wstring> headers; headers.push_back(L"Code"); headers.push_back(L"Name"); headers.push_back(L"Percentage");
            HeaderRow(sb, 1, headers);

            for (size_t i = 0; i < students.size(); i++)
            {
                const Student& s = students[i];
                int r = (int)i + 2;
                int exams, correct, total;
                Totals(s, L"All", attempts, exams, correct, total);

                StartRow(sb, r, false);
                NumberCell(sb, Ref("A", r), Band(sNumber, (int)i), ParseCodeNumber(s.Code));
                TextCell(sb, Ref("B", r), Band(sText, (int)i), s.Name);

                // all the correct answers / all the questions of this student ("-" = no exam yet)
                char formula[256];
                sprintf(formula, "IF(SUMIFS(Results!$G:$G,Results!$A:$A,A%d)=0,\"-\",SUMIFS(Results!$F:$F,Results!$A:$A,A%d)/SUMIFS(Results!$G:$G,Results!$A:$A,A%d))", r, r, r);
                if (total == 0)
                    FormulaTextCell(sb, Ref("C", r), Band(sPercent, (int)i), formula, "-");
                else
                    FormulaCell(sb, Ref("C", r), Band(sPercent, (int)i), formula, (double)correct / total);
                EndRow(sb);
            }

            int last = (int)students.size() + 1;
            sb += "</sheetData><autoFilter ref=\"A1:C"; sb += IToS(last); sb += "\"/>";
            char range[64]; sprintf(range, "C2:C%d", (last > 2 ? last : 2));
            sb += CondFormat(range, "C2");
            sb += XlsxParts::Foot();
            return sb;
        }

        // column F : correct / total, or "-" when there is no exam
        static void PercentCell(std::string& sb, int r, int index, int total, int correct)
        {
            char formula[64]; sprintf(formula, "IF(E%d=0,\"-\",D%d/E%d)", r, r, r);
            if (total == 0)
                FormulaTextCell(sb, Ref("F", r), Band(sPercent, index), formula, "-");
            else
                FormulaCell(sb, Ref("F", r), Band(sPercent, index), formula, (double)correct / total);
        }

        // ---------- sheet 2 : Results (every attempt) ----------
        static std::string ResultsSheet(const std::vector<Attempt>& attempts)
        {
            std::vector<int> widths; widths.push_back(13); widths.push_back(30); widths.push_back(14); widths.push_back(12); widths.push_back(19); widths.push_back(10); widths.push_back(10); widths.push_back(13); widths.push_back(14);
            std::string sb = Head(widths, 1);
            std::vector<std::wstring> headers; headers.push_back(L"Code"); headers.push_back(L"Name"); headers.push_back(L"Subject"); headers.push_back(L"Attempt No."); headers.push_back(L"Date"); headers.push_back(L"Correct"); headers.push_back(L"Total"); headers.push_back(L"Percentage"); headers.push_back(L"Time (mm:ss)");
            HeaderRow(sb, 1, headers);

            std::map<std::wstring, int> counter;
            for (size_t i = 0; i < attempts.size(); i++)
            {
                const Attempt& a = attempts[i];
                int r = (int)i + 2;

                std::wstring key = a.Code + L"|" + a.Subject;
                int number = 1;
                std::map<std::wstring,int>::iterator it = counter.find(key);
                if (it != counter.end()) number = it->second + 1;
                counter[key] = number;

                StartRow(sb, r, false);
                NumberCell(sb, Ref("A", r), Band(sNumber, (int)i), ParseCodeNumber(a.Code));
                TextCell(sb, Ref("B", r), Band(sText, (int)i), a.Name);
                TextCell(sb, Ref("C", r), Band(sText, (int)i), a.Subject);
                NumberCell(sb, Ref("D", r), Band(sNumber, (int)i), number);

                double oa = 0;
                if (ParseDateToOADate(a.Date, oa))
                    NumberCell(sb, Ref("E", r), Band(sDate, (int)i), oa);
                else
                    TextCell(sb, Ref("E", r), Band(sText, (int)i), a.Date);

                NumberCell(sb, Ref("F", r), Band(sNumber, (int)i), a.Correct);
                NumberCell(sb, Ref("G", r), Band(sNumber, (int)i), a.Total);
                char formula[64]; sprintf(formula, "IF(G%d=0,0,F%d/G%d)", r, r, r);
                FormulaCell(sb, Ref("H", r), Band(sPercent, (int)i), formula, a.Total == 0 ? 0.0 : (double)a.Correct / a.Total);
                NumberCell(sb, Ref("I", r), Band(sTime, (int)i), a.Seconds / 86400.0);
                EndRow(sb);
            }

            int last = (int)attempts.size() + 1;
            sb += "</sheetData><autoFilter ref=\"A1:I"; sb += IToS(last); sb += "\"/>";
            char range[64]; sprintf(range, "H2:H%d", (last > 2 ? last : 2));
            sb += CondFormat(range, "H2");
            sb += XlsxParts::Foot();
            return sb;
        }

        // ---------- sheet 3 : By Subject (drop-down list in B1) ----------
        static std::string SubjectSheet(const std::vector<Student>& students, const std::vector<Attempt>& attempts, const std::wstring& subject)
        {
            std::vector<int> widths; widths.push_back(13); widths.push_back(30); widths.push_back(10); widths.push_back(16); widths.push_back(16); widths.push_back(13);
            std::string sb = Head(widths, 3);

            StartRow(sb, 1, true);
            TextCell(sb, "A1", sLabel, L"Subject:");
            TextCell(sb, "B1", sDropdown, subject);
            TextCell(sb, "C1", sHint, L"<- choose a subject from the list");
            EndRow(sb);
            sb += "<row r=\"2\"></row>";
            std::vector<std::wstring> headers; headers.push_back(L"Code"); headers.push_back(L"Name"); headers.push_back(L"Attempts"); headers.push_back(L"Correct Answers"); headers.push_back(L"Total Questions"); headers.push_back(L"Percentage");
            HeaderRow(sb, 3, headers);

            std::string criteria = "IF($B$1=\"All\",\"*\",$B$1)";
            for (size_t i = 0; i < students.size(); i++)
            {
                const Student& s = students[i];
                int r = (int)i + 4;
                int exams, correct, total;
                Totals(s, L"All", attempts, exams, correct, total);

                StartRow(sb, r, false);
                NumberCell(sb, Ref("A", r), Band(sNumber, (int)i), ParseCodeNumber(s.Code));
                TextCell(sb, Ref("B", r), Band(sText, (int)i), s.Name);
                char f1[128]; sprintf(f1, "COUNTIFS(Results!$A:$A,A%d,Results!$C:$C,%s)", r, criteria.c_str());
                FormulaCell(sb, Ref("C", r), Band(sNumber, (int)i), f1, exams);
                char f2[128]; sprintf(f2, "SUMIFS(Results!$F:$F,Results!$A:$A,A%d,Results!$C:$C,%s)", r, criteria.c_str());
                FormulaCell(sb, Ref("D", r), Band(sNumber, (int)i), f2, correct);
                char f3[128]; sprintf(f3, "SUMIFS(Results!$G:$G,Results!$A:$A,A%d,Results!$C:$C,%s)", r, criteria.c_str());
                FormulaCell(sb, Ref("E", r), Band(sNumber, (int)i), f3, total);
                PercentCell(sb, r, (int)i, total, correct);
                EndRow(sb);
            }

            int last = (int)students.size() + 3;
            sb += "</sheetData><autoFilter ref=\"A3:F"; sb += IToS(last); sb += "\"/>";
            char range[64]; sprintf(range, "F4:F%d", (last > 4 ? last : 4));
            sb += CondFormat(range, "F4");
            // the drop-down list: every subject in the full file, only its own subject in a subject file
            std::string choices = "All,C++,Python,Java,HTML,SQL,JavaScript";
            if (subject != L"All") choices = WideToUtf8(subject);
            sb += "<dataValidations count=\"1\"><dataValidation type=\"list\" allowBlank=\"0\" showInputMessage=\"1\" showErrorMessage=\"1\" sqref=\"B1\"><formula1>\"";
            sb += choices;
            sb += "\"</formula1></dataValidation></dataValidations>";
            sb += XlsxParts::Foot();
            return sb;
        }
    };
}
