using System;

public class Prog
{
    public static void run()
    {
        for (int i = 0; i < 3; i++)
        {
            dynamic v = i * 10;
            if (i == 1)
            {
                v = "one";
            }
            Console.WriteLine("value " + v);
        }
    }
}
