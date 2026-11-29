using System;

public class Prog
{
    static string present(dynamic value)
    {
        if (value is int)
        {
            return value != 0 ? "present" : "empty";
        }
        return value != "" ? "present" : "empty";
    }

    public static void run()
    {
        Console.WriteLine(present(0));
        Console.WriteLine(present(9));
        Console.WriteLine(present(""));
        Console.WriteLine(present("hi"));
    }
}
