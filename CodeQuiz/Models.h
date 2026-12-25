#pragma once
#include <string>
#include <vector>

// Data classes used by the application
namespace CodeQuiz
{
    struct Question
    {
        std::wstring Prompt;
        std::wstring Options[4];
        int Correct;            // index of the correct option (0..3)
        std::wstring Explanation;    // feedback shown after answering

        Question() : Correct(0) {}
        Question(const std::wstring& prompt, const std::wstring& a, const std::wstring& b,
            const std::wstring& c, const std::wstring& d, int correct, const std::wstring& explanation)
            : Prompt(prompt), Correct(correct), Explanation(explanation)
        {
            Options[0] = a; Options[1] = b; Options[2] = c; Options[3] = d;
        }
    };

    struct Attempt
    {
        std::wstring Code;
        std::wstring Name;
        std::wstring Subject;
        std::wstring Date;
        int Correct;
        int Total;
        int Seconds;

        Attempt() : Correct(0), Total(0), Seconds(0) {}

        int Percent() const
        {
            return Total == 0 ? 0 : (Correct * 100) / Total;
        }
    };

    struct Student
    {
        std::wstring Code;
        std::wstring Name;
    };

    // one line of the class report
    struct StudentRow
    {
        std::wstring Code;
        std::wstring Name;
        int Exams;
        int Correct;
        int Total;

        StudentRow() : Exams(0), Correct(0), Total(0) {}

        int Percent() const
        {
            return Total == 0 ? 0 : (Correct * 100) / Total;
        }
    };
}
