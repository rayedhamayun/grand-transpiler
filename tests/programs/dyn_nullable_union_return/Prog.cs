using System;

public class Prog
{
    static dynamic pick(int n)
    {
        if (n == 0)
        {
            return null;
        }
        if (n == 1)
        {
            return "one";
        }
        return n;
    }

    public static void run()
    {
        for (int i = 0; i < 3; i++)
        {
            dynamic v = pick(i);
            if (v == null)
            {
                Console.WriteLine("none");
            }
            else
            {
                Console.WriteLine("got " + v);
            }
        }
    }
}
