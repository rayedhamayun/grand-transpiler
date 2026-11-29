using System;

class Leaf
{
    public int value = 42;
}

class Branch
{
    public Leaf leaf = new Leaf();

    public Leaf child()
    {
        return leaf;
    }
}

class Root
{
    public Branch branch = new Branch();

    public Branch child()
    {
        return branch;
    }
}

public class Prog
{
    public static int read(dynamic root)
    {
        return root.child().child().value;
    }

    public static void run()
    {
        Console.WriteLine(new Root().child().child().value);
    }
}
