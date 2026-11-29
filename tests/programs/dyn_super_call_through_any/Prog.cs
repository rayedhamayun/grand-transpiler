using System;

class Base
{
    public virtual string describe()
    {
        return "base";
    }
}

class Derived : Base
{
    public override string describe()
    {
        return base.describe() + "+derived";
    }
}

public class Prog
{
    public static void run()
    {
        dynamic v = new Base();
        Console.WriteLine(v.describe());
        v = new Derived();
        Console.WriteLine(v.describe());
    }
}
