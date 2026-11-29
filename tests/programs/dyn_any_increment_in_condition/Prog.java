public class Prog {
    public static void run() {
        Object i = 0;
        String seen = "";
        while (true) {
            int before = (Integer) i;
            i = before + 1;
            if (!(before < 3)) {
                break;
            }
            seen = seen + i;
        }
        System.out.println(seen + " " + i);
        Object j = 5;
        while (true) {
            j = (Integer) j - 1;
            if (!((Integer) j > 1)) {
                break;
            }
            seen = seen + "-" + j;
        }
        System.out.println(seen + " " + j);
    }
}
