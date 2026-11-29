using System;

public class Prog
{
    static string present(dynamic s)
    {
        return s != "" ? "yes " + s : "no";
    }

    static dynamic firstNonEmpty(dynamic a, dynamic b)
    {
        if (a != "")
        {
            return a;
        }
        return b;
    }

    public static void run()
    {
        Console.WriteLine(present(""));
        Console.WriteLine(present("a"));
        Console.WriteLine(firstNonEmpty("", "fallback"));
        Console.WriteLine(firstNonEmpty("first", "fallback"));
        dynamic s = "";
        while (s == "")
        {
            s = s + "filled";
        }
        Console.WriteLine(s);
    }
}
