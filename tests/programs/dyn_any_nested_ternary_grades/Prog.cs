using System;

public class Prog
{
    static dynamic grade(dynamic score)
    {
        return score >= 90 ? "A" : score >= 80 ? "B" : score >= 70 ? "C" : score >= 0 ? (dynamic)"F" : -1;
    }

    public static void run()
    {
        string line = "";
        dynamic s = 95;
        while (s > -20)
        {
            line = line + grade(s) + " ";
            s = s - 12;
        }
        Console.WriteLine(line);
    }
}
