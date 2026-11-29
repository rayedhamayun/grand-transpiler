using System;

public class Prog
{
    static int gcd(int a, int b)
    {
        return b == 0 ? a : gcd(b, a % b);
    }

    static int lcm(int a, int b)
    {
        return a / gcd(a, b) * b;
    }

    static int digitSum(int n)
    {
        int sum = 0;
        while (n > 0)
        {
            sum += n % 10;
            n /= 10;
        }
        return sum;
    }

    static bool isPerfect(int n)
    {
        int sum = 0;
        for (int d = 1; d < n; d++)
        {
            if (n % d == 0)
            {
                sum += d;
            }
        }
        return sum == n;
    }

    static string toBase(int n, int b)
    {
        if (n < b)
        {
            return "" + n;
        }
        return toBase(n / b, b) + (n % b);
    }

    public static void run()
    {
        Console.WriteLine(gcd(84, 36) + " " + gcd(17, 5) + " " + lcm(4, 6) + " " + lcm(21, 6));
        Console.WriteLine(digitSum(98765) + " " + digitSum(0) + " " + digitSum(1001));
        string perfect = "";
        for (int n = 2; n < 500; n++)
        {
            if (isPerfect(n))
            {
                perfect = perfect + n + " ";
            }
        }
        Console.WriteLine(perfect);
        Console.WriteLine(toBase(10, 2) + " " + toBase(255, 8) + " " + toBase(100, 3));
    }
}
