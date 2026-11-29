using System;

public class Prog
{
    static dynamic twice(dynamic value)
    {
        return value + value;
    }

    public static void run()
    {
        Console.WriteLine(twice(21));
        Console.WriteLine(twice("ab"));
        dynamic mixed = 4;
        mixed = twice(mixed);
        Console.WriteLine(mixed);
        mixed = "x";
        mixed = twice(mixed);
        Console.WriteLine(mixed);
    }
}
