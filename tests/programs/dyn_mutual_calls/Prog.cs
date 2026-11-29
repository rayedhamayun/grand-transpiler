using System;

public class Prog
{
    static bool isEven(dynamic n)
    {
        return n == 0 ? true : isOdd(n - 1);
    }

    static bool isOdd(dynamic n)
    {
        return n == 0 ? false : isEven(n - 1);
    }

    public static void run()
    {
        for (int i = 0; i < 5; i++)
        {
            Console.WriteLine(i + (isEven(i) ? " even" : " odd"));
        }
    }
}
