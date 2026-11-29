using System;

class Num
{
    public int value;

    public Num(int value)
    {
        this.value = value;
    }
}

class Str
{
    public string text;

    public Str(string text)
    {
        this.text = text;
    }
}

class Add
{
    public dynamic left;
    public dynamic right;

    public Add(dynamic left, dynamic right)
    {
        this.left = left;
        this.right = right;
    }
}

class Mul
{
    public dynamic left;
    public dynamic right;

    public Mul(dynamic left, dynamic right)
    {
        this.left = left;
        this.right = right;
    }
}

class Neg
{
    public dynamic inner;

    public Neg(dynamic inner)
    {
        this.inner = inner;
    }
}

class Ref
{
    public string name;

    public Ref(string name)
    {
        this.name = name;
    }
}

class Let
{
    public string name;
    public dynamic value;
    public dynamic body;

    public Let(string name, dynamic value, dynamic body)
    {
        this.name = name;
        this.value = value;
        this.body = body;
    }
}

class Binding
{
    public string name;
    public dynamic value;
    public dynamic next;

    public Binding(string name, dynamic value, dynamic next)
    {
        this.name = name;
        this.value = value;
        this.next = next;
    }
}

public class Prog
{
    static dynamic lookup(dynamic env, string name)
    {
        while (env != null)
        {
            if (env.name == name)
            {
                return env.value;
            }
            env = env.next;
        }
        return 0;
    }

    static dynamic evaluate(dynamic e, dynamic env)
    {
        if (e is Num)
        {
            return e.value;
        }
        if (e is Str)
        {
            return e.text;
        }
        if (e is Add)
        {
            return evaluate(e.left, env) + evaluate(e.right, env);
        }
        if (e is Mul)
        {
            return evaluate(e.left, env) * evaluate(e.right, env);
        }
        if (e is Neg)
        {
            return -evaluate(e.inner, env);
        }
        if (e is Ref)
        {
            return lookup(env, e.name);
        }
        return evaluate(e.body, new Binding(e.name, evaluate(e.value, env), env));
    }

    static string show(dynamic e)
    {
        if (e is Num)
        {
            return "" + e.value;
        }
        if (e is Str)
        {
            return "'" + e.text + "'";
        }
        if (e is Add)
        {
            return "(" + show(e.left) + " + " + show(e.right) + ")";
        }
        if (e is Mul)
        {
            return show(e.left) + " * " + show(e.right);
        }
        if (e is Neg)
        {
            return "-" + show(e.inner);
        }
        if (e is Ref)
        {
            return e.name;
        }
        return "let " + e.name + " = " + show(e.value) + " in " + show(e.body);
    }

    static int size(dynamic e)
    {
        if (e is Add || e is Mul)
        {
            return 1 + size(e.left) + size(e.right);
        }
        if (e is Neg)
        {
            return 1 + size(e.inner);
        }
        if (e is Let)
        {
            return 1 + size(e.value) + size(e.body);
        }
        return 1;
    }

    static void report(dynamic e)
    {
        Console.WriteLine(show(e) + " => " + evaluate(e, null) + " [" + size(e) + " nodes]");
    }

    public static void run()
    {
        report(new Let("x", new Num(6), new Add(new Mul(new Ref("x"), new Num(7)), new Neg(new Ref("x")))));
        report(new Add(new Str("n="), new Let("y", new Num(2), new Mul(new Ref("y"), new Ref("y")))));
        report(new Add(new Add(new Num(1), new Num(2)), new Str("!")));
        report(new Let("a", new Str("hi"), new Add(new Ref("a"), new Ref("a"))));
        report(new Let("x", new Num(1), new Let("x", new Add(new Ref("x"), new Num(10)), new Mul(new Ref("x"), new Ref("x")))));
        report(new Add(new Ref("unbound"), new Num(5)));
    }
}
