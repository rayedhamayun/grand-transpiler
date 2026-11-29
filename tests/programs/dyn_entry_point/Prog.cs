using System;

public class Prog
{
    static dynamic greeting = "hi";
    static dynamic times = 2;

    public static void Main()
    {
        for (dynamic i = 0; i < times; i++)
        {
            greeting = greeting + "!";
        }
        Console.WriteLine(greeting);
    }
}
