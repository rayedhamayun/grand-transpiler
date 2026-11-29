using System;

class Calc
{
    public int total = 0;

    public Calc add(int amount)
    {
        total = total + amount;
        return this;
    }
}

public class Prog
{
    public static void run()
    {
        dynamic calc = new Calc();
        dynamic step = 5;
        dynamic big = step * 10;
        calc.add(step).add(big);
        Console.WriteLine(calc.total);
    }
}
