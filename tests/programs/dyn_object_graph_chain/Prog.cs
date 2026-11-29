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
    public static void run()
    {
        dynamic root = new Root();
        Console.WriteLine(root.child().child().value);
        dynamic branch = root.child();
        branch.leaf.value = 7;
        Console.WriteLine(root.branch.leaf.value);
    }
}
