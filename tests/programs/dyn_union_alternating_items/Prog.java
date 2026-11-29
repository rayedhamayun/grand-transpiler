public class Prog {
    static Object item(int i) {
        if (i % 2 == 0) {
            return i * i;
        }
        return "x" + i;
    }

    public static void run() {
        int numbers = 0;
        String words = "";
        for (int i = 0; i < 7; i++) {
            Object v = item(i);
            if (v instanceof Integer) {
                numbers += (Integer) v;
            } else {
                words = words + v;
            }
        }
        System.out.println(numbers + " " + words);
        System.out.println("" + item(3) + item(4));
    }
}
