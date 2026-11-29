public class Prog {
    static Object parse(int flag) {
        if (flag > 0) {
            return flag * 100;
        }
        return "invalid";
    }

    static String cents(int n) {
        return "$" + (n / 100) + "." + (n % 100 < 10 ? "0" : "") + (n % 100);
    }

    static String shout(String s) {
        return s + "!";
    }

    static String show(int flag) {
        Object r = parse(flag);
        if (r instanceof Integer) {
            return cents((Integer) r + 5);
        }
        return shout((String) r);
    }

    public static void run() {
        System.out.println(show(3));
        System.out.println(show(0));
        System.out.println(show(12));
    }
}
