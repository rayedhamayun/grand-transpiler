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

    static int sum(dynamic t)
    {
        return t == null ? 0 : t.value + sum(t.left) + sum(t.right);
    }

    static int leaves(dynamic t)
    {
        if (t == null)
        {
            return 0;
        }
        if (t.left == null && t.right == null)
        {
            return 1;
        }
        return leaves(t.left) + leaves(t.right);
    }

    public static void run()
    {
        Tree t = new Tree(1, new Tree(2, new Tree(4, null, null), null), new Tree(3, new Tree(5, null, new Tree(6, null, null)), new Tree(7, null, null)));
        Console.WriteLine(depth(t) + " " + sum(t) + " " + leaves(t));
        Console.WriteLine(depth(t.right) + " " + sum(t.left) + " " + leaves(null));
    }
}
