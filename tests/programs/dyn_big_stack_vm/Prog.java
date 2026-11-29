class Instr {
    String op;
    Object arg;
    Instr next = null;
    Instr target = null;

    Instr(String op, Object arg) {
        this.op = op;
        this.arg = arg;
    }
}

class Frame {
    Object value;
    Frame below;

    Frame(Object value, Frame below) {
        this.value = value;
        this.below = below;
    }
}

class Machine {
    Frame stack = null;
    String output = "";
    int steps = 0;

    void push(Object v) {
        stack = new Frame(v, stack);
    }

    Object pop() {
        Frame top = stack;
        stack = top.below;
        return top.value;
    }

    int depth() {
        int n = 0;
        for (Frame f = stack; f != null; f = f.below) {
            n++;
        }
        return n;
    }

    String run(Instr start) {
        Instr pc = start;
        while (pc != null && steps < 200) {
            steps++;
            String op = pc.op;
            Instr next = pc.next;
            if (op.equals("push")) {
                push(pc.arg);
            } else if (op.equals("add")) {
                Object b = pop();
                Object a = pop();
                if (a instanceof Integer && b instanceof Integer) {
                    push((Integer) a + (Integer) b);
                } else {
                    push("" + a + b);
                }
            } else if (op.equals("mul")) {
                Object b = pop();
                Object a = pop();
                push((Integer) a * (Integer) b);
            } else if (op.equals("dup")) {
                Object a = pop();
                push(a);
                push(a);
            } else if (op.equals("swap")) {
                Object b = pop();
                Object a = pop();
                push(b);
                push(a);
            } else if (op.equals("print")) {
                output = output + pop() + " ";
            } else if (op.equals("jz")) {
                if (pop().equals(0)) {
                    next = pc.target;
                }
            } else if (op.equals("jmp")) {
                next = pc.target;
            }
            pc = next;
        }
        return output;
    }
}

public class Prog {
    static Instr link(Instr a, Instr b) {
        a.next = b;
        return b;
    }

    static Instr program1() {
        Instr start = new Instr("push", "sum=");
        Instr at = link(start, new Instr("push", 2));
        at = link(at, new Instr("push", 3));
        at = link(at, new Instr("add", null));
        at = link(at, new Instr("add", null));
        link(at, new Instr("print", null));
        return start;
    }

    static Instr countdown(int from) {
        Instr start = new Instr("push", from);
        Instr loop = link(start, new Instr("dup", null));
        Instr at = link(loop, new Instr("print", null));
        at = link(at, new Instr("push", -1));
        at = link(at, new Instr("add", null));
        at = link(at, new Instr("dup", null));
        Instr test = link(at, new Instr("jz", null));
        Instr back = link(test, new Instr("jmp", null));
        Instr end = link(back, new Instr("push", "done"));
        link(end, new Instr("print", null));
        test.target = end;
        back.target = loop;
        return start;
    }

    static Instr program3() {
        Instr start = new Instr("push", "ab");
        Instr at = link(start, new Instr("dup", null));
        at = link(at, new Instr("add", null));
        at = link(at, new Instr("push", 6));
        at = link(at, new Instr("push", 7));
        at = link(at, new Instr("mul", null));
        at = link(at, new Instr("swap", null));
        at = link(at, new Instr("print", null));
        link(at, new Instr("print", null));
        return start;
    }

    public static void run() {
        Machine m = new Machine();
        System.out.println(m.run(program1()) + "| " + m.steps + " " + m.depth());
        Machine c = new Machine();
        System.out.println(c.run(countdown(3)) + "| " + c.steps + " " + c.depth());
        Machine p = new Machine();
        System.out.println(p.run(program3()) + "| " + p.steps + " " + p.depth());
    }
}
