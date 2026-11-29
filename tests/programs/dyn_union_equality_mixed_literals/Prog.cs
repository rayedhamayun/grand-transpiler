using System;

public class Prog
{
    static string check(dynamic v)
    {
        string out_ = "";
        out_ = out_ + (v is string && v == "3" ? "S" : "-");
        out_ = out_ + (v is int && v == 3 ? "N" : "-");
        out_ = out_ + (!(v is string) || v != "x" ? "!x" : "x");
        return out_;
    }

    public static void run()
    {
        dynamic v = 3;
        Console.WriteLine(check(v));
        v = "3";
        Console.WriteLine(check(v));
        v = "x";
        Console.WriteLine(check(v));
        v = 4;
        Console.WriteLine(check(v));
    }
}
