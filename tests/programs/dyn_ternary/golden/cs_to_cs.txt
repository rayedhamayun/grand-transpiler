using System;

public class Prog
{
    public static void run()
    {
        for (int i = 0; i < 4; i++)
        {
            dynamic size = i < 2 ? "small" : "large";
            dynamic score = i % 2 == 0 ? i * 10 : i;
            Console.WriteLine(size + " " + score);
        }
    }
}
