using System;

class Term
{
    public int coef;
    public int exp;
    public Term next;

    public Term(int coef, int exp, Term next)
    {
        this.coef = coef;
        this.exp = exp;
        this.next = next;
    }
}

class Poly
{
    public Term head = null;

    public Poly add(int coef, int exp)
    {
        if (coef == 0)
        {
            return this;
        }
        if (head == null || head.exp < exp)
        {
            head = new Term(coef, exp, head);
            return this;
        }
        Term at = head;
        while (at.next != null && at.next.exp >= exp)
        {
            at = at.next;
        }
        if (at.exp == exp)
        {
            at.coef += coef;
            dropZeros();
            return this;
        }
        at.next = new Term(coef, exp, at.next);
        return this;
    }

    public void dropZeros()
    {
        while (head != null && head.coef == 0)
        {
            head = head.next;
        }
        Term at = head;
        while (at != null && at.next != null)
        {
            if (at.next.coef == 0)
            {
                at.next = at.next.next;
            }
            else
            {
                at = at.next;
            }
        }
    }

    public Poly plus(Poly o)
    {
        Poly out_ = new Poly();
        Term t = head;
        while (t != null)
        {
            out_.add(t.coef, t.exp);
            t = t.next;
        }
        t = o.head;
        while (t != null)
        {
            out_.add(t.coef, t.exp);
            t = t.next;
        }
        return out_;
    }

    public Poly times(Poly o)
    {
        Poly out_ = new Poly();
        Term a = head;
        while (a != null)
        {
            Term b = o.head;
            while (b != null)
            {
                out_.add(a.coef * b.coef, a.exp + b.exp);
                b = b.next;
            }
            a = a.next;
        }
        return out_;
    }

    public Poly derivative()
    {
        Poly out_ = new Poly();
        Term t = head;
        while (t != null)
        {
            if (t.exp > 0)
            {
                out_.add(t.coef * t.exp, t.exp - 1);
            }
            t = t.next;
        }
        return out_;
    }

    public int at(int x)
    {
        int sum = 0;
        Term t = head;
        while (t != null)
        {
            int power = 1;
            for (int i = 0; i < t.exp; i++)
            {
                power *= x;
            }
            sum += t.coef * power;
            t = t.next;
        }
        return sum;
    }

    public int degree()
    {
        return head == null ? -1 : head.exp;
    }

    public string text()
    {
        if (head == null)
        {
            return "0";
        }
        string out_ = "";
        Term t = head;
        while (t != null)
        {
            int c = t.coef;
            int size = c < 0 ? -c : c;
            if (out_ == "")
            {
                out_ = c < 0 ? "-" : "";
            }
            else
            {
                out_ = out_ + (c < 0 ? " - " : " + ");
            }
            if (size != 1 || t.exp == 0)
            {
                out_ = out_ + size;
            }
            if (t.exp > 0)
            {
                out_ = out_ + "x" + (t.exp > 1 ? "^" + t.exp : "");
            }
            t = t.next;
        }
        return out_;
    }
}

public class Prog
{
    public static void run()
    {
        Poly p = new Poly().add(3, 2).add(-1, 1).add(5, 0);
        Poly q = new Poly().add(1, 1).add(-2, 0);
        Console.WriteLine("p = " + p.text() + ", q = " + q.text());
        Console.WriteLine("p + q = " + p.plus(q).text());
        Console.WriteLine("p * q = " + p.times(q).text() + " (degree " + p.times(q).degree() + ")");
        Console.WriteLine("p' = " + p.derivative().text() + ", p'' = " + p.derivative().derivative().text() + ", p''' = " + p.derivative().derivative().derivative().text());
        string values = "";
        for (int x = -2; x <= 2; x++)
        {
            values = values + p.at(x) + " ";
        }
        Console.WriteLine("p(-2..2) = " + values);
        Poly cancel = new Poly().add(1, 3).add(2, 1).plus(new Poly().add(-1, 3).add(-2, 1).add(7, 0));
        Console.WriteLine("cancel = " + cancel.text() + " (degree " + cancel.degree() + ")");
        Poly square = q.times(q).times(q);
        Console.WriteLine("q^3 = " + square.text() + " at 3 = " + square.at(3));
    }
}
