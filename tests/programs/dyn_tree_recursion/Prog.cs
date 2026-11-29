using System;

class Tree
{
    public int value;
    public dynamic left;
    public dynamic right;

    public Tree(int value, dynamic left, dynamic right)
    {
        this.value = value;
        this.left = left;
        this.right = right;
    }
}

public class Prog
{
    static int sum(dynamic t)
    {
        if (t == null)
        {
            return 0;
        }
        return t.value + sum(t.left) + sum(t.right);
    }

    static int depth(dynamic t)
    {
        if (t == null)
        {
            return 0;
        }
        int l = depth(t.left);
        int r = depth(t.right);
        return 1 + (l > r ? l : r);
    }

    public static void run()
    {
        Tree tree = new Tree(1, new Tree(2, new Tree(4, null, null), null), new Tree(3, null, null));
        Console.WriteLine(sum(tree));
        Console.WriteLine(depth(tree));
    }
}
