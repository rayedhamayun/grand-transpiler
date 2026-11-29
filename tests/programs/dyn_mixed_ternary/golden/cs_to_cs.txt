using System;

public class Prog
{
    public static void run()
    {
        for (int i = 0; i < 3; i++)
        {
            dynamic v = i == 1 ? (dynamic)"one" : (dynamic)(i * 10);
            Console.WriteLine("value " + v);
        }
    }
}
