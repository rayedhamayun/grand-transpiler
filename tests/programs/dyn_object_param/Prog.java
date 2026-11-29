class Counter {
    int count = 0;
    int step;

    Counter(int step) {
        this.step = step;
    }

    int tick() {
        count += step;
        return count;
    }
}

public class Prog {
    static int advance(Counter counter, int times) {
        int last = 0;
        for (int i = 0; i < times; i++) {
            last = counter.tick();
        }
        return last;
    }

    public static void run() {
        System.out.println(advance(new Counter(4), 3));
        Counter shared = new Counter(10);
        advance(shared, 2);
        System.out.println(shared.count);
    }
}
