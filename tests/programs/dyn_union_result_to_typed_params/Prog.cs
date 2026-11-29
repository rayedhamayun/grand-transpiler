using System;

public class Prog
{
    static dynamic parse(int flag)
    {
        return flag > 0 ? flag * 100 : (dynamic)"invalid";
    }

    static string cents(int n)
    {
        return "$" + (n / 100) + "." + (n % 100 < 10 ? "0" : "") + (n % 100);
    }

    static string shout(string s)
    {
        return s + "!";
    }

    static string show(int flag)
    {
        dynamic r = parse(flag);
        if (r is int)
        {
            return cents(r + 5);
        }
        return shout(r);
    }

    public static void run()
    {
        Console.WriteLine(show(3));
        Console.WriteLine(show(0));
        Console.WriteLine(show(12));
    }
}
