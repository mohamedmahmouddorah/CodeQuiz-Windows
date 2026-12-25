#pragma once
#include "Models.h"
#include <vector>
#include <string>

// All the questions: 6 subjects x 15 questions
namespace CodeQuiz
{
    class QuestionBank
    {
    public:
        QuestionBank() = delete;

        static std::vector<Question> Get(const std::wstring& subject)
        {
            std::vector<Question> q;
            if (subject == L"C++") Cpp(q);
            else if (subject == L"Python") Python(q);
            else if (subject == L"Java") Java(q);
            else if (subject == L"HTML") Html(q);
            else if (subject == L"SQL") Sql(q);
            else if (subject == L"JavaScript") Js(q);
            return q;
        }

    private:
        static void Add(std::vector<Question>& q, const std::wstring& p, const std::wstring& a, const std::wstring& b, const std::wstring& c, const std::wstring& d, int correct, const std::wstring& why)
        {
            q.push_back(Question(p, a, b, c, d, correct, why));
        }

        static void Cpp(std::vector<Question>& q)
        {
            Add(q, L"Which keyword is used to define a constant variable in C++?", L"static", L"const", L"final", L"define", 1, L"const makes a variable read-only.");
            Add(q, L"Which operator gets the address of a variable?", L"*", L"&", L"->", L"::", 1, L"The & operator returns the address.");
            Add(q, L"Which object is used to print output in C++?", L"cin", L"print", L"cout", L"echo", 2, L"cout writes to the standard output.");
            Add(q, L"What is the index of the first element in an array?", L"0", L"1", L"-1", L"It depends", 0, L"Array indexes start at 0.");
            Add(q, L"Which keyword allocates memory dynamically?", L"malloc", L"alloc", L"new", L"create", 2, L"new allocates memory on the heap.");
            Add(q, L"Which keyword releases memory allocated with new?", L"free", L"delete", L"remove", L"clear", 1, L"delete releases heap memory.");
            Add(q, L"What is the default access level of class members?", L"public", L"protected", L"private", L"internal", 2, L"Class members are private by default.");
            Add(q, L"Which loop always runs at least one time?", L"for", L"while", L"do-while", L"range for", 2, L"do-while checks the condition after the body.");
            Add(q, L"Which symbol starts a single-line comment?", L"#", L"//", L"/*", L"--", 1, L"// comments out the rest of the line.");
            Add(q, L"What is the result of 7 / 2 with two int values?", L"3.5", L"4", L"3", L"2", 2, L"Integer division drops the fraction.");
            Add(q, L"Which function is called when an object is created?", L"destructor", L"constructor", L"main", L"friend", 1, L"The constructor initializes the object.");
            Add(q, L"Which operator is the scope resolution operator?", L"::", L".", L"->", L":", 0, L":: accesses a name inside a scope.");
            Add(q, L"Which header is needed to use cout?", L"<stdio.h>", L"<string>", L"<iostream>", L"<cmath>", 2, L"cout is declared in <iostream>.");
            Add(q, L"Which statement exits a loop immediately?", L"continue", L"break", L"stop", L"skip", 1, L"break leaves the loop.");
            Add(q, L"Which concept allows many functions with the same name?", L"Overloading", L"Encapsulation", L"Inheritance", L"Casting", 0, L"Overloaded functions differ in parameters.");
        }

        static void Python(std::vector<Question>& q)
        {
            Add(q, L"Which keyword defines a function in Python?", L"func", L"def", L"function", L"lambda", 1, L"def starts a function definition.");
            Add(q, L"Which symbol starts a comment in Python?", L"//", L"/*", L"#", L"--", 2, L"# starts a comment.");
            Add(q, L"Which type is created by [1, 2, 3]?", L"tuple", L"list", L"set", L"dict", 1, L"Square brackets create a list.");
            Add(q, L"Which type cannot be changed after creation?", L"list", L"dict", L"set", L"tuple", 3, L"Tuples are immutable.");
            Add(q, L"What does len('code') return?", L"3", L"4", L"5", L"Error", 1, L"The string has 4 characters.");
            Add(q, L"What is the result of 7 // 2?", L"3.5", L"3", L"4", L"1", 1, L"// is floor division.");
            Add(q, L"What is the result of 2 ** 3?", L"6", L"5", L"8", L"9", 2, L"** is the power operator.");
            Add(q, L"Which function reads input from the user?", L"read()", L"scan()", L"input()", L"get()", 2, L"input() returns the typed text.");
            Add(q, L"What defines a code block in Python?", L"Braces", L"Indentation", L"Semicolons", L"Parentheses", 1, L"Python uses indentation.");
            Add(q, L"Which keyword handles an exception?", L"catch", L"except", L"error", L"rescue", 1, L"try is followed by except.");
            Add(q, L"Which method adds an item to the end of a list?", L"add()", L"push()", L"append()", L"insertEnd()", 2, L"append() adds at the end.");
            Add(q, L"Which keyword imports a module?", L"include", L"using", L"import", L"require", 2, L"import loads a module.");
            Add(q, L"What does range(3) produce?", L"1, 2, 3", L"0, 1, 2", L"0, 1, 2, 3", L"3 only", 1, L"range starts at 0 and stops before 3.");
            Add(q, L"Which value means 'nothing' in Python?", L"null", L"nil", L"None", L"void", 2, L"None represents no value.");
            Add(q, L"Which method is the class constructor?", L"__init__", L"__start__", L"constructor", L"__new_object__", 0, L"__init__ initializes a new object.");
        }

        static void Java(std::vector<Question>& q)
        {
            Add(q, L"Which method is the entry point of a Java program?", L"start()", L"main()", L"run()", L"init()", 1, L"Execution starts at main().");
            Add(q, L"Which keyword creates a subclass?", L"implements", L"inherits", L"extends", L"super", 2, L"extends is used for inheritance.");
            Add(q, L"Which keyword makes a variable constant?", L"const", L"final", L"static", L"fixed", 1, L"final variables cannot be reassigned.");
            Add(q, L"Which type is not a primitive type?", L"int", L"char", L"String", L"boolean", 2, L"String is a class.");
            Add(q, L"Which keyword creates an object?", L"new", L"create", L"make", L"object", 0, L"new creates an instance.");
            Add(q, L"What is the size of an int in Java?", L"16 bits", L"32 bits", L"64 bits", L"Depends on the OS", 1, L"int is always 32 bits.");
            Add(q, L"Which keyword is used to implement an interface?", L"extends", L"uses", L"implements", L"interface", 2, L"A class implements an interface.");
            Add(q, L"Which method prints a line to the console?", L"System.out.println()", L"console.log()", L"printf only", L"echo()", 0, L"println prints and adds a new line.");
            Add(q, L"How do you get the length of an array arr?", L"arr.size()", L"arr.length", L"arr.length()", L"len(arr)", 1, L"Arrays have a length field.");
            Add(q, L"Which method compares the content of two strings?", L"==", L"equals()", L"same()", L"match()", 1, L"equals() compares the characters.");
            Add(q, L"Which keyword refers to the current object?", L"self", L"me", L"this", L"current", 2, L"this refers to the current instance.");
            Add(q, L"Which block always runs after try?", L"catch", L"finally", L"throw", L"final", 1, L"finally runs with or without an exception.");
            Add(q, L"What does JVM stand for?", L"Java Virtual Machine", L"Java Visual Mode", L"Java Verified Method", L"Joint Virtual Memory", 0, L"The JVM runs Java bytecode.");
            Add(q, L"Which access modifier is the most restrictive?", L"public", L"protected", L"default", L"private", 3, L"private is visible only inside the class.");
            Add(q, L"Which collection does not allow duplicates?", L"ArrayList", L"LinkedList", L"HashSet", L"Vector", 2, L"A Set keeps unique items.");
        }

        static void Html(std::vector<Question>& q)
        {
            Add(q, L"What does HTML stand for?", L"HyperText Markup Language", L"HighText Machine Language", L"Hyper Transfer Main Link", L"Home Tool Markup Language", 0, L"HTML is a markup language.");
            Add(q, L"Which tag creates a hyperlink?", L"<link>", L"<a>", L"<href>", L"<url>", 1, L"<a href=...> creates a link.");
            Add(q, L"Which tag shows an image?", L"<image>", L"<pic>", L"<img>", L"<src>", 2, L"<img src=...> shows an image.");
            Add(q, L"Which tag is the largest heading?", L"<h6>", L"<heading>", L"<h1>", L"<head>", 2, L"<h1> is the top level heading.");
            Add(q, L"Which tag creates a line break?", L"<br>", L"<lb>", L"<break>", L"<hr>", 0, L"<br> breaks the line.");
            Add(q, L"Which tag creates an unordered list?", L"<ol>", L"<ul>", L"<li>", L"<list>", 1, L"<ul> is an unordered list.");
            Add(q, L"Which tag creates a table row?", L"<td>", L"<th>", L"<tr>", L"<row>", 2, L"<tr> is a table row.");
            Add(q, L"Which attribute gives alternative text to an image?", L"title", L"alt", L"text", L"name", 1, L"alt describes the image.");
            Add(q, L"Which input type hides the typed characters?", L"text", L"hidden", L"password", L"secure", 2, L"type=password masks the text.");
            Add(q, L"Where is the page title written?", L"Inside <body>", L"Inside <head>", L"After </html>", L"Inside <footer>", 1, L"<title> belongs in <head>.");
            Add(q, L"Which tag is used for a drop-down list?", L"<select>", L"<dropdown>", L"<option>", L"<input>", 0, L"<select> contains <option> items.");
            Add(q, L"Which declaration starts an HTML5 page?", L"<html5>", L"<!DOCTYPE html>", L"<?xml?>", L"<version 5>", 1, L"<!DOCTYPE html> declares HTML5.");
            Add(q, L"Which tag groups the navigation links?", L"<menuLinks>", L"<navigate>", L"<nav>", L"<links>", 2, L"<nav> groups navigation links.");
            Add(q, L"Which tag makes text important (bold)?", L"<strong>", L"<i>", L"<big>", L"<mark>", 0, L"<strong> marks important text.");
            Add(q, L"Which tag collects user input and sends it?", L"<input-group>", L"<form>", L"<send>", L"<fieldset>", 1, L"<form> submits the user's data.");
        }

        static void Sql(std::vector<Question>& q)
        {
            Add(q, L"Which statement reads data from a table?", L"GET", L"SELECT", L"READ", L"SHOW DATA", 1, L"SELECT retrieves rows.");
            Add(q, L"Which statement adds a new row?", L"ADD ROW", L"UPDATE", L"INSERT INTO", L"CREATE", 2, L"INSERT INTO adds rows.");
            Add(q, L"Which statement changes existing data?", L"UPDATE", L"ALTER DATA", L"MODIFY", L"CHANGE", 0, L"UPDATE modifies rows.");
            Add(q, L"Which statement removes rows?", L"DROP", L"DELETE", L"REMOVE", L"ERASE", 1, L"DELETE removes rows.");
            Add(q, L"Which clause filters rows?", L"ORDER BY", L"GROUP BY", L"WHERE", L"FILTER", 2, L"WHERE sets a condition.");
            Add(q, L"Which clause sorts the result?", L"SORT BY", L"ORDER BY", L"ARRANGE", L"GROUP BY", 1, L"ORDER BY sorts the rows.");
            Add(q, L"Which function counts rows?", L"SUM()", L"TOTAL()", L"COUNT()", L"NUMBER()", 2, L"COUNT() returns the number of rows.");
            Add(q, L"Which key uniquely identifies each row?", L"Foreign key", L"Primary key", L"Index key", L"Candidate value", 1, L"A primary key is unique and not null.");
            Add(q, L"Which key links one table to another?", L"Foreign key", L"Primary key", L"Super key", L"Link key", 0, L"A foreign key references another table.");
            Add(q, L"Which statement creates a new table?", L"NEW TABLE", L"MAKE TABLE", L"CREATE TABLE", L"ADD TABLE", 2, L"CREATE TABLE defines a table.");
            Add(q, L"Which keyword returns only different values?", L"UNIQUE", L"DISTINCT", L"DIFFERENT", L"SINGLE", 1, L"DISTINCT removes duplicates.");
            Add(q, L"Which operator searches for a pattern?", L"MATCH", L"SEARCH", L"LIKE", L"FIND", 2, L"LIKE matches text patterns.");
            Add(q, L"Which join returns only matching rows?", L"INNER JOIN", L"LEFT JOIN", L"RIGHT JOIN", L"FULL JOIN", 0, L"INNER JOIN keeps matches only.");
            Add(q, L"Which clause filters groups?", L"WHERE", L"HAVING", L"GROUP IF", L"LIMIT", 1, L"HAVING filters after GROUP BY.");
            Add(q, L"Which statement deletes a whole table?", L"DELETE TABLE", L"REMOVE TABLE", L"DROP TABLE", L"CLEAR TABLE", 2, L"DROP TABLE removes the table itself.");
        }

        static void Js(std::vector<Question>& q)
        {
            Add(q, L"Which keyword declares a constant in JavaScript?", L"var", L"let", L"const", L"static", 2, L"const cannot be reassigned.");
            Add(q, L"Which symbol starts a single-line comment?", L"#", L"//", L"<!--", L"**", 1, L"// starts a comment.");
            Add(q, L"What does typeof 'hello' return?", L"text", L"char", L"string", L"object", 2, L"Text values are strings.");
            Add(q, L"Which operator compares value and type?", L"=", L"==", L"===", L"!=", 2, L"=== is strict equality.");
            Add(q, L"Which function writes to the browser console?", L"console.log()", L"print()", L"echo()", L"write.console()", 0, L"console.log() prints messages.");
            Add(q, L"Which method adds an item to the end of an array?", L"add()", L"push()", L"append()", L"insert()", 1, L"push() adds at the end.");
            Add(q, L"What is the result of '5' + 2?", L"7", L"52", L"Error", L"NaN", 1, L"+ joins text when one side is a string.");
            Add(q, L"Which keyword defines a function?", L"def", L"func", L"function", L"method", 2, L"function declares a function.");
            Add(q, L"Which method selects an element by its id?", L"getElementById()", L"selectId()", L"findId()", L"getId()", 0, L"It belongs to the document object.");
            Add(q, L"Which event happens when a button is clicked?", L"onpress", L"onclick", L"onhit", L"ontouchdown", 1, L"onclick fires on a click.");
            Add(q, L"What is the value of a declared variable with no value?", L"null", L"0", L"undefined", L"empty", 2, L"It is undefined until assigned.");
            Add(q, L"Which method converts JSON text to an object?", L"JSON.parse()", L"JSON.stringify()", L"JSON.object()", L"toObject()", 0, L"JSON.parse() reads JSON text.");
            Add(q, L"Which property gives the number of items in an array?", L"size", L"count", L"length", L"total", 2, L"length holds the number of items.");
            Add(q, L"Which statement handles errors?", L"if...else", L"try...catch", L"switch", L"for...of", 1, L"catch receives the error.");
            Add(q, L"Which function runs code after a delay?", L"setDelay()", L"wait()", L"setTimeout()", L"sleep()", 2, L"setTimeout() schedules a function.");
        }
    };
}
