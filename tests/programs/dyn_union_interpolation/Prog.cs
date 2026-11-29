using System;

public class Prog
{
    static string label(dynamic value)
    {
        return $"[{value}]";
    }

    public static void run()
    {
        Console.WriteLine(label(5));
        Console.WriteLine(label("five"));
        dynamic mixed = 1;
        Console.WriteLine($"now {mixed}");
        mixed = "one";
        Console.WriteLine($"now {mixed}");
    }
}
