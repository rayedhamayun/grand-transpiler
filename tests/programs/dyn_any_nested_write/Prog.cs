using System;

class Inner
{
    public int value = 1;
    public string name = "in";
}

class Outer
{
    public Inner inner = new Inner();
    public int count = 0;
}

public class Prog
{
    public static void run()
    {
        dynamic o = new Outer();
        o.inner.value = 5;
        o.inner.value += 3;
        o.inner.name = o.inner.name + "ner";
        o.count = o.inner.value * 2;
        Console.WriteLine(o.inner.value);
        Console.WriteLine(o.inner.name);
        Console.WriteLine(o.count);
        dynamic other = o.inner;
        other.value = 100;
        Console.WriteLine(o.inner.value + o.count);
    }
}
