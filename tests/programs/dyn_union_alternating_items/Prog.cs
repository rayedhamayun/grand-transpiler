using System;

public class Prog
{
    static dynamic item(int i)
    {
        return i % 2 == 0 ? i * i : (dynamic)("x" + i);
    }

    public static void run()
    {
        int numbers = 0;
        string words = "";
        for (int i = 0; i < 7; i++)
        {
            dynamic v = item(i);
            if (v is int)
            {
                numbers += v;
            }
            else
            {
                words = words + v;
            }
        }
        Console.WriteLine(numbers + " " + words);
        Console.WriteLine(item(3) + item(4));
    }
}
