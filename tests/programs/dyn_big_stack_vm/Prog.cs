using System;

class Instr
{
    public string op;
    public dynamic arg;
    public dynamic next = null;
    public dynamic target = null;

    public Instr(string op, dynamic arg)
    {
        this.op = op;
        this.arg = arg;
    }
}

class Frame
{
    public dynamic value;
    public dynamic below;

    public Frame(dynamic value, dynamic below)
    {
        this.value = value;
        this.below = below;
    }
}

class Machine
{
    public dynamic stack = null;
    public string output = "";
    public int steps = 0;

    public void push(dynamic v)
    {
        stack = new Frame(v, stack);
    }

    public dynamic pop()
    {
        dynamic top = stack;
        stack = top.below;
        return top.value;
    }

    public int depth()
    {
        int n = 0;
        dynamic f = stack;
        while (f != null)
        {
            n++;
            f = f.below;
        }
        return n;
    }

    public string run(dynamic start)
    {
        dynamic pc = start;
        while (pc != null && steps < 200)
        {
            steps++;
            string op = pc.op;
            dynamic next = pc.next;
            if (op == "push")
            {
                push(pc.arg);
            }
            else if (op == "add")
            {
                dynamic b = pop();
                dynamic a = pop();
                push(a + b);
            }
            else if (op == "mul")
            {
                dynamic b = pop();
                dynamic a = pop();
                push(a * b);
            }
            else if (op == "dup")
            {
                dynamic a = pop();
                push(a);
                push(a);
            }
            else if (op == "swap")
            {
                dynamic b = pop();
                dynamic a = pop();
                push(b);
                push(a);
            }
            else if (op == "print")
            {
                output = output + pop() + " ";
            }
            else if (op == "jz")
            {
                if (object.Equals(pop(), 0))
                {
                    next = pc.target;
                }
            }
            else if (op == "jmp")
            {
                next = pc.target;
            }
            pc = next;
        }
        return output;
    }
}

public class Prog
{
    static dynamic link(dynamic a, dynamic b)
    {
        a.next = b;
        return b;
    }

    static dynamic program1()
    {
        Instr start = new Instr("push", "sum=");
        dynamic at = link(start, new Instr("push", 2));
        at = link(at, new Instr("push", 3));
        at = link(at, new Instr("add", null));
        at = link(at, new Instr("add", null));
        link(at, new Instr("print", null));
        return start;
    }

    static dynamic countdown(int from)
    {
        Instr start = new Instr("push", from);
        dynamic loop = link(start, new Instr("dup", null));
        dynamic at = link(loop, new Instr("print", null));
        at = link(at, new Instr("push", -1));
        at = link(at, new Instr("add", null));
        at = link(at, new Instr("dup", null));
        dynamic test = link(at, new Instr("jz", null));
        dynamic back = link(test, new Instr("jmp", null));
        dynamic end = link(back, new Instr("push", "done"));
        link(end, new Instr("print", null));
        test.target = end;
        back.target = loop;
        return start;
    }

    static dynamic program3()
    {
        Instr start = new Instr("push", "ab");
        dynamic at = link(start, new Instr("dup", null));
        at = link(at, new Instr("add", null));
        at = link(at, new Instr("push", 6));
        at = link(at, new Instr("push", 7));
        at = link(at, new Instr("mul", null));
        at = link(at, new Instr("swap", null));
        at = link(at, new Instr("print", null));
        link(at, new Instr("print", null));
        return start;
    }

    public static void run()
    {
        Machine m = new Machine();
        Console.WriteLine(m.run(program1()) + "| " + m.steps + " " + m.depth());
        Machine c = new Machine();
        Console.WriteLine(c.run(countdown(3)) + "| " + c.steps + " " + c.depth());
        Machine p = new Machine();
        Console.WriteLine(p.run(program3()) + "| " + p.steps + " " + p.depth());
    }
}
