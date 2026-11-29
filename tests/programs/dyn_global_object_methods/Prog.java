class Counter {
    int count = 0;

    int tick() {
        count = count + 1;
        return count;
    }
}

public class Prog {
    static Object shared = new Counter();

    static int bump() {
        return ((Counter) shared).tick();
    }

    static int peek() {
        return ((Counter) shared).count;
    }

    public static void run() {
        bump();
        bump();
        System.out.println(peek());
        shared = new Counter();
        System.out.println(bump() + peek());
    }
}
