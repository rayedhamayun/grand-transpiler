class Handler {
    String take(Object v) {
        return "base " + v;
    }
}

class Doubler extends Handler {
    @Override
    String take(Object v) {
        if (v instanceof Integer) {
            return "double " + ((Integer) v * 2);
        }
        return super.take(v);
    }
}

public class Prog {
    static void feed(Handler h, Object v) {
        System.out.println(h.take(v));
    }

    public static void run() {
        Handler plain = new Handler();
        Handler twice = new Doubler();
        feed(plain, 4);
        feed(plain, "four");
        feed(twice, 4);
        feed(twice, "four");
    }
}
