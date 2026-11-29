class Rng {
    int seed;

    Rng(int seed) {
        this.seed = seed;
    }

    int next() {
        seed = (seed * 75 + 74) % 65537;
        return seed;
    }

    int below(int n) {
        return next() % n;
    }
}

class Customer {
    int id;
    int arrival;
    int work;
    Customer next = null;

    Customer(int id, int arrival, int work) {
        this.id = id;
        this.arrival = arrival;
        this.work = work;
    }
}

class Teller {
    String name;
    int busyUntil = 0;
    int served = 0;
    int worked = 0;

    Teller(String name) {
        this.name = name;
    }
}

class Line {
    Customer head = null;
    Customer tail = null;
    int length = 0;
    int longest = 0;

    void join(Customer c) {
        if (tail == null) {
            head = c;
        } else {
            tail.next = c;
        }
        tail = c;
        length++;
        if (length > longest) {
            longest = length;
        }
    }

    Customer leave() {
        Customer c = head;
        if (c != null) {
            head = c.next;
            if (head == null) {
                tail = null;
            }
            length--;
        }
        return c;
    }
}

public class Prog {
    public static void run() {
        Rng rng = new Rng(2024);
        Line line = new Line();
        Teller a = new Teller("A");
        Teller b = new Teller("B");
        int ids = 0;
        int totalWait = 0;
        int maxWait = 0;
        int served = 0;
        for (int tick = 1; tick <= 40; tick++) {
            if (rng.below(10) < 6) {
                ids++;
                line.join(new Customer(ids, tick, 1 + rng.below(5)));
            }
            for (int t = 0; t < 2; t++) {
                Teller teller = t == 0 ? a : b;
                if (teller.busyUntil <= tick && line.length > 0) {
                    Customer c = line.leave();
                    int wait = tick - c.arrival;
                    totalWait += wait;
                    if (wait > maxWait) {
                        maxWait = wait;
                    }
                    teller.busyUntil = tick + c.work;
                    teller.served++;
                    teller.worked += c.work;
                    served++;
                }
            }
            if (tick % 10 == 0) {
                System.out.println("tick " + tick + ": " + ids + " arrived, " + served + " served, " + line.length + " waiting");
            }
        }
        System.out.println("A served " + a.served + " (" + a.worked + " ticks), B served " + b.served + " (" + b.worked + " ticks)");
        System.out.println("average wait " + (served == 0 ? 0 : totalWait / served) + ", longest wait " + maxWait + ", longest line " + line.longest);
    }
}
