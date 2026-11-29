class Counter {
    Object count = 0;
    Object step;

    Counter(Object step) {
        this.step = step;
    }

    Object tick() {
        count = (Integer) count + (Integer) step;
        return count;
    }
}

public class Prog {
    public static void run() {
        Counter c = new Counter(3);
        c.tick();
        c.tick();
        System.out.println(c.tick());
        c.step = -1;
        System.out.println((Integer) c.tick() + (Integer) c.tick());
        c.step = c.count;
        System.out.println(c.tick());
    }
}
