using System;

public class Prog
{
    static string repeat(string s, int n)
    {
        string out_ = "";
        for (int i = 0; i < n; i++)
        {
            out_ = out_ + s;
        }
        return out_;
    }

    static string padLeft(string s, int width, string fill)
    {
        string out_ = s;
        while (out_.Length < width)
        {
            out_ = fill + out_;
        }
        return out_;
    }

    static string box(string text)
    {
        string edge = "+" + repeat("-", text.Length + 2) + "+";
        return edge + "|" + " " + text + " " + "|" + edge;
    }

    public static void run()
    {
        Console.WriteLine(repeat("ab", 3) + "|" + repeat("x", 0) + "|");
        Console.WriteLine(padLeft("42", 6, "0") + " " + padLeft("toolong", 3, "*"));
        Console.WriteLine(box("hi"));
        string a = repeat("na", 4) + " batman";
        string b = "nananana" + " " + "batman";
        Console.WriteLine(a == b ? "same text" : "different text");
        Console.WriteLine(a.Length + b.Length + " " + (a.Length > 10 ? "long" : "short"));
        string table = "";
        for (int i = 1; i <= 3; i++)
        {
            table = table + padLeft("" + i * i * i, 4, " ") + ";";
        }
        Console.WriteLine(table);
    }
}
