using System;

public class Prog
{
    public static void run()
    {
        dynamic v = 0;
        int steps = 0;
        while (v is int)
        {
            v = v > 3 ? (dynamic)("done after " + v) : v + 1;
            steps++;
        }
        Console.WriteLine(v + " in " + steps);
        dynamic w = "start";
        while (w is string)
        {
            w = w.Length > 7 ? w.Length : (dynamic)(w + "+");
        }
        Console.WriteLine(w * 2);
    }
}
