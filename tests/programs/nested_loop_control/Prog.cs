using System;

public class Prog
{
    static bool isPrime(int n)
    {
        if (n < 2)
        {
            return false;
        }
        for (int d = 2; d * d <= n; d++)
        {
            if (n % d == 0)
            {
                return false;
            }
        }
        return true;
    }

    public static void run()
    {
        string primes = "";
        int found = 0;
        for (int n = 2; found < 10; n++)
        {
            if (!isPrime(n))
            {
                continue;
            }
            primes = primes + n + " ";
            found++;
        }
        Console.WriteLine(primes);
        for (int row = 1; row <= 5; row++)
        {
            string line = "";
            for (int col = 1; col <= row; col++)
            {
                if (col == 4)
                {
                    line = line + "...";
                    break;
                }
                line = line + (row * col) + " ";
            }
            Console.WriteLine(line);
        }
        int m = 1;
        int steps = 0;
        do
        {
            m = m * 3;
            steps++;
        } while (m < 500);
        Console.WriteLine(m + " after " + steps);
        int pairs = 0;
        int i = 0;
        while (i < 6)
        {
            int j = i;
            while (true)
            {
                j++;
                if (j > 6)
                {
                    break;
                }
                if ((i + j) % 3 != 0)
                {
                    continue;
                }
                pairs++;
            }
            i++;
        }
        Console.WriteLine(pairs + " pairs");
    }
}
