using System;

class Acc
{
    public dynamic total;

    public Acc(dynamic start)
    {
        total = start;
    }

    public Acc add(dynamic x)
    {
        total = total + x;
        return this;
    }
}

public class Prog
{
    public static void run()
    {
        Acc a = new Acc(0);
        a.add(5).add(7);
        Acc b = new Acc("");
        b.add("x").add(3).add("y");
        Console.WriteLine(a.total);
        Console.WriteLine(b.total);
        Console.WriteLine(new Acc(a.total).add(b.total).total);
    }
}
