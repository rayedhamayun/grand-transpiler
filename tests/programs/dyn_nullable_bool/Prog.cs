using System;

public class Prog
{
    static dynamic answer = null;

    static void decide(bool yes)
    {
        answer = yes;
    }

    static string show()
    {
        if (answer == null)
        {
            return "undecided";
        }
        return answer ? "yes" : "no";
    }

    public static void run()
    {
        Console.WriteLine(show());
        decide(true);
        Console.WriteLine(show());
        decide(false);
        Console.WriteLine(show());
    }
}
