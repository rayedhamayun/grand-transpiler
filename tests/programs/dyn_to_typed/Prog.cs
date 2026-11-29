using System;

public class Prog
{
    static int half(int n)
    {
        return n / 2;
    }

    static string shout(string s)
    {
        return s + "!";
    }

    public static void run()
    {
        dynamic value = 40;
        dynamic word = "hey";
        int typed = value;
        Console.WriteLine(typed + 2);
        Console.WriteLine(half(value));
        Console.WriteLine(shout(word));
    }
}
