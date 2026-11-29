using System;

public class Prog
{
    static dynamic factorial(dynamic n)
    {
        if (n <= 1)
        {
            return 1;
        }
        return n * factorial(n - 1);
    }

    static dynamic repeat(dynamic text, dynamic times)
    {
        if (times == 0)
        {
            return "";
        }
        return text + repeat(text, times - 1);
    }

    public static void run()
    {
        Console.WriteLine(factorial(6));
        Console.WriteLine(repeat("ab", 3));
    }
}
