using System;

public class Prog
{
    static string measure(dynamic v)
    {
        if (v is string)
        {
            return "text " + v;
        }
        return "doubled " + (v * 2);
    }

    public static void run()
    {
        Console.WriteLine(measure("abc"));
        Console.WriteLine(measure(8));
    }
}
