using System;

public class Prog
{
    static int length(int a, int b)
    {
        return a * b;
    }

    static string label(int n)
    {
        return "#" + n;
    }

    public static void run()
    {
        dynamic area = length(3, 4);
        dynamic tag = label(area);
        Console.WriteLine(area);
        Console.WriteLine(tag);
    }
}
