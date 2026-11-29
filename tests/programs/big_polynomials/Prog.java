class Term {
    int coef;
    int exp;
    Term next;

    Term(int coef, int exp, Term next) {
        this.coef = coef;
        this.exp = exp;
        this.next = next;
    }
}

class Poly {
    Term head = null;

    Poly add(int coef, int exp) {
        if (coef == 0) {
            return this;
        }
        if (head == null || head.exp < exp) {
            head = new Term(coef, exp, head);
            return this;
        }
        Term at = head;
        while (at.next != null && at.next.exp >= exp) {
            at = at.next;
        }
        if (at.exp == exp) {
            at.coef += coef;
            dropZeros();
            return this;
        }
        at.next = new Term(coef, exp, at.next);
        return this;
    }

    void dropZeros() {
        while (head != null && head.coef == 0) {
            head = head.next;
        }
        Term at = head;
        while (at != null && at.next != null) {
            if (at.next.coef == 0) {
                at.next = at.next.next;
            } else {
                at = at.next;
            }
        }
    }

    Poly plus(Poly o) {
        Poly out = new Poly();
        for (Term t = head; t != null; t = t.next) {
            out.add(t.coef, t.exp);
        }
        for (Term t = o.head; t != null; t = t.next) {
            out.add(t.coef, t.exp);
        }
        return out;
    }

    Poly times(Poly o) {
        Poly out = new Poly();
        for (Term a = head; a != null; a = a.next) {
            for (Term b = o.head; b != null; b = b.next) {
                out.add(a.coef * b.coef, a.exp + b.exp);
            }
        }
        return out;
    }

    Poly derivative() {
        Poly out = new Poly();
        for (Term t = head; t != null; t = t.next) {
            if (t.exp > 0) {
                out.add(t.coef * t.exp, t.exp - 1);
            }
        }
        return out;
    }

    int at(int x) {
        int sum = 0;
        for (Term t = head; t != null; t = t.next) {
            int power = 1;
            for (int i = 0; i < t.exp; i++) {
                power *= x;
            }
            sum += t.coef * power;
        }
        return sum;
    }

    int degree() {
        return head == null ? -1 : head.exp;
    }

    String text() {
        if (head == null) {
            return "0";
        }
        String out = "";
        for (Term t = head; t != null; t = t.next) {
            int c = t.coef;
            int size = c < 0 ? -c : c;
            if (out.equals("")) {
                out = c < 0 ? "-" : "";
            } else {
                out = out + (c < 0 ? " - " : " + ");
            }
            if (size != 1 || t.exp == 0) {
                out = out + size;
            }
            if (t.exp > 0) {
                out = out + "x" + (t.exp > 1 ? "^" + t.exp : "");
            }
        }
        return out;
    }
}

public class Prog {
    public static void run() {
        Poly p = new Poly().add(3, 2).add(-1, 1).add(5, 0);
        Poly q = new Poly().add(1, 1).add(-2, 0);
        System.out.println("p = " + p.text() + ", q = " + q.text());
        System.out.println("p + q = " + p.plus(q).text());
        System.out.println("p * q = " + p.times(q).text() + " (degree " + p.times(q).degree() + ")");
        System.out.println("p' = " + p.derivative().text() + ", p'' = " + p.derivative().derivative().text() + ", p''' = " + p.derivative().derivative().derivative().text());
        String values = "";
        for (int x = -2; x <= 2; x++) {
            values = values + p.at(x) + " ";
        }
        System.out.println("p(-2..2) = " + values);
        Poly cancel = new Poly().add(1, 3).add(2, 1).plus(new Poly().add(-1, 3).add(-2, 1).add(7, 0));
        System.out.println("cancel = " + cancel.text() + " (degree " + cancel.degree() + ")");
        Poly square = q.times(q).times(q);
        System.out.println("q^3 = " + square.text() + " at 3 = " + square.at(3));
    }
}
