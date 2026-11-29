using System;

public class Prog
{
    static string show(int a, int b)
    {
        return a + "/" + b + "=" + (a / b) + " r" + a % b;
    }

    public static void run()
    {
        Console.WriteLine(show(17, 5) + "  " + show(-17, 5));
        Console.WriteLine(show(17, -5) + "  " + show(-17, -5));
        Console.WriteLine(show(4, 7) + "  " + show(-4, 7) + "  " + show(0, 3));
        int x = 1000;
        x /= 7;
        x %= 13;
        x *= -9;
        x /= 4;
        Console.WriteLine(x);
        int digits = 0;
        int n = -98765;
        while (n != 0)
        {
            n /= 10;
            digits++;
        }
        Console.WriteLine(digits + " digits");
        Console.WriteLine(-7 / 2 * 2 + -7 % 2);
    }
}
